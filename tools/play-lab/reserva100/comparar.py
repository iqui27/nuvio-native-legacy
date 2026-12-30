"""Servidor privado de dois prefixos sintéticos, uma chamada por processo."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from itertools import permutations
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time

HD = "/hd.mp4"
UHD = "/outra.mp4"
ANTES = "/origem.mp4?token=velho"
NOVA = "/origem.mp4?token=novo"
MODOS = ["direto", "sequencial", "concorrente"]
RESTRITOS = [
    "manual", "antigo", "sem_4k", "marcada", "edicao", "idioma", "hdr",
    "incerta", "canais", "legenda", "outro_id", "sem_id", "outra_chave", "provedor",
    "cabecalhos", "velha_lista",
]
INVALIDOS = ["aviso", "intervalo", "mime", "truncada", "grande", "sem_206"]
ABANDONOS = ["voltar", "perfil", "sessao", "novo_pedido"]
MUDANCAS = ["lista", "revisao", "manual_apos"]
PARES = [
    ("pronta", 0, 0), ("rapida", 20, 0), ("antes_hd", 20, 65),
    ("ambas_lentas", 60, 120), ("limite", 90, 140), ("tardia", 135, 170),
    ("atrasada", 260, 0), ("erro4", 40, 90), ("dupla", 0, 0),
    ("dupla_tardia", 240, 30), ("expira_hd", 0, 80), ("hd_antes_404", 55, 0),
]
CAMPOS = ("altura entregas usou abertura_us decisao_us entrega_us retorno_us inicio_hd_us "
          "fim_hd_us fim_4k_us status_4k erro_4k ok_4k corpo_4k sonda_hd resultado_hd "
          "compartilhada alteracao_us cancelou_us liberacao_us recuo_us r150 r30000 r30001 e150").split()

class HTTP(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

    def flush_headers(self):
        tamanho = sum(map(len, getattr(self, "_headers_buffer", ())))
        super().flush_headers()
        self.item[7] += tamanho

    def do_GET(self):
        r = self.server.rodada
        preparar = r is None
        cab = len(self.raw_requestline) + sum(len(k)+len(v)+4 for k, v in self.headers.items()) + 2
        self.item = item = [self.command, self.path, self.headers.get("Range"), 0, 0, 0, cab, 0]
        if r is not None:
            r["pedidos"].append(item)
        try:
            if self.command == "HEAD" and self.path == "/":
                self.send_response(200)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            if preparar:
                assert self.path in (HD, ANTES, NOVA)
                if self.path in self.server.vencidas:
                    self.send_response(404)
                    self.send_header("Content-Length", "0")
                    self.end_headers()
                else:
                    self.send_response(200)
                    self.send_header("Content-Length", "65536")
                    self.send_header("Content-Type", "video/mp4")
                    self.end_headers()
                    if self.command == "GET":
                        self.wfile.write(bytes(65536))
                return
            assert self.command == "GET" and self.path in (HD, UHD)
            caso = r["caso"]
            eh4k = self.path == UHD
            teto = 128 if eh4k else 64
            assert item[2] == f"bytes=0-{teto-1}"
            atraso = r["atraso4" if eh4k else "atrasoh"]
            if atraso:
                time.sleep(atraso / 1000)
            invalida = (caso in ("dupla", "dupla_tardia") or
                        (caso == "erro4" and eh4k) or (caso in ("expira_hd", "hd_antes_404") and not eh4k))
            if invalida:
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            tipo = "text/plain" if eh4k and caso == "mime" else "video/mp4"
            inicio = 128 if eh4k and caso == "intervalo" else 0
            tamanho = 64 if eh4k and caso == "truncada" else teto
            if eh4k and caso == "grande":
                # Header above cap. Do not send more body than the requested range.
                tamanho = 65536
            status = 200 if eh4k and caso == "sem_206" else 206
            self.send_response(status)
            self.send_header("Content-Type", tipo)
            self.send_header("Content-Length", str(tamanho))
            if status == 206:
                self.send_header("Content-Range", f"bytes {inicio}-{inicio+teto-1}/65536")
            self.end_headers()
            if tamanho > teto:
                return
            assinatura = b"html" if eh4k and caso == "aviso" else b"ftyp"
            self.wfile.write(b"\x00\x00\x00\x18" + assinatura + bytes(tamanho - 8))
            item[3] = tamanho
        except (ConnectionResetError, BrokenPipeError):
            item[4] = 1
        except Exception as exc:
            self.server.falhas.append(type(exc).__name__)
        finally:
            item[5] = 1

    do_HEAD = do_GET


def chamar(args, pasta):
    p = subprocess.run(args, env=dict(os.environ, NUVIO_DADOS=str(pasta), HOME=str(pasta),
                                      TMPDIR=str(pasta)), text=True, timeout=18,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if p.returncode:
        for line in p.stdout.splitlines():
            if "Assertion " in line or line.startswith(("LAB ", "TRACE ")):
                print(line[:280], file=sys.stderr)
        raise RuntimeError(f"erro {args[0]} {args[1]} {p.returncode}")
    return p.stdout


def dados(servidor, prioridade, raiz):
    s = str(servidor.server_port)
    servidor.rodada = None
    recuo = raiz / "recuo"
    recuo.mkdir()
    servidor.vencidas = set()
    assert "ETAPA origem_automatica" in chamar(["./semente", "inicial", "primeira", str(prioridade), s], recuo)
    servidor.vencidas = {ANTES}
    assert "ETAPA recuo_2" in chamar(["./semente", "recuo", "automatico", str(prioridade), s], recuo)
    assert not servidor.falhas
    return recuo


def rodar(srv, recuo, prioridade, i, intervalo, modo, janela, caso, d4, dh):
    prova = caso not in RESTRITOS
    srv.rodada = r = {"caso": caso, "atraso4": d4, "atrasoh": dh, "pedidos": []}
    with tempfile.TemporaryDirectory(dir=recuo.parent) as sub:
        pasta = shutil.copytree(recuo, Path(sub) / "dados")
        args = ["./medir", caso, srv.server_port, modo, intervalo, prioridade, janela, int(prova)]
        try:
            saida = chamar(list(map(str, args)), pasta)
        except Exception:
            print("ERROR", prioridade, caso, d4, dh, modo, janela, file=sys.stderr)
            raise
    # Wait for late canceled server handlers after the player time was captured.
    fim = time.monotonic() + 2
    while any(not x[5] for x in r["pedidos"]) and time.monotonic() < fim:
        time.sleep(.002)
    assert not srv.falhas and all(x[5] for x in r["pedidos"]), (caso, srv.falhas)
    linha, = [x[4:] for x in saida.splitlines() if x.startswith("LAB ")]
    assert re.fullmatch(r"-?\d+(,-?\d+){24}", linha)
    amostra = dict(zip(CAMPOS, map(int, linha.split(","))))
    altura = amostra["altura"]
    hd = [x for x in r["pedidos"] if x[0] == "GET" and x[1] == HD]
    uhd = [x for x in r["pedidos"] if x[0] == "GET" and x[1] == UHD]
    cab = [x for x in r["pedidos"] if x[:3] == ["HEAD", "/", None]]
    assert len(r["pedidos"]) == len(hd) + len(uhd) + len(cab)
    usa = modo and prova
    assert len(hd) == int(altura == 1080 or (modo == 2 and prova)), (modo, caso, len(hd), altura)
    assert len(uhd) <= int(usa)
    if altura == 2160:
        assert len(uhd) == 1 and amostra["ok_4k"]
        assert amostra["fim_4k_us"] < janela * 1000
    if caso in RESTRITOS:
        assert altura == 1080 and not uhd
    if caso in ABANDONOS:
        assert altura == (0 if modo else 1080)
    if caso in MUDANCAS + INVALIDOS or caso in ("dupla", "dupla_tardia", "erro4", "atrasada", "tardia"):
        assert altura == 1080
    if caso in ("dupla", "dupla_tardia"):
        assert amostra["sonda_hd"] == 3 and amostra["recuo_us"] >= 0
        assert all(amostra[k] == 1 for k in ("r150","r30000","r30001","e150"))
    b4 = sum(x[3] for x in uhd)
    bh = sum(x[3] for x in hd)
    assert b4 <= 128 and bh <= 64
    print("maxima" if prioridade else "equilibrio", i, intervalo, caso, d4, dh,
          MODOS[modo], janela if modo else 0, linha, len(hd), len(uhd), len(cab),
          bh, b4, sum(x[4] for x in r["pedidos"]),
          *[sum(x[k] for x in grupo) for grupo in (hd, uhd) for k in (6, 7)],
          sep=",", flush=True)


def main():
    assert __debug__ and {n for _,n in socket.if_nameindex()} == {"lo"}
    grupo = sys.argv[1]
    n = int(sys.argv[2])
    print("prioridade,n,intervalo_us,caso,d4_ms,dh_ms,modo,janela_ms," +
          ",".join(CAMPOS) + ",get_hd,get_4k,head_raiz,envio_hd,envio_4k,interrompidos,"
          "cab_pedido_hd,cab_resposta_hd,cab_pedido_4k,cab_resposta_4k", flush=True)
    with ThreadingHTTPServer(("127.0.0.1", 0), HTTP) as srv:
        srv.rodada = None
        srv.falhas = []
        threading.Thread(target=srv.serve_forever, daemon=True).start()
        try:
            for p in ((0,) if grupo == "piloto" else (0,1)):
                with tempfile.TemporaryDirectory() as raiz:
                    recuo = dados(srv, p, Path(raiz))
                    if grupo == "piloto":
                        casos = [PARES[0], PARES[2], PARES[8], PARES[9], ("voltar", 150, 150),
                                 ("lista", 150, 150), ("revisao", 150, 150),
                                 ("perfil", 150, 150), ("intervalo", 0, 60)]
                        rodadas = [(100, 16667, casos)]
                    elif grupo == "controles":
                        casos = ([(k, 0, 70) for k in INVALIDOS] +
                                 [(k, 180, 180) for k in ABANDONOS + MUDANCAS] +
                                 [(k, 0, 0) for k in RESTRITOS])
                        rodadas = [(100, 16667, casos)]
                    elif grupo == "pares":
                        rodadas = [(100, j, PARES) for j in (16667, 1000)]
                    elif grupo == "sensivel":
                        rodadas = [(t, 16667, [PARES[2], PARES[4], PARES[5], PARES[6]]) for t in (80,120)]
                    else:
                        raise ValueError(grupo)
                    for janela, intervalo, casos in rodadas:
                        for i in range(n):
                            for j, (caso, d4, dh) in enumerate(casos):
                                ordem = list(permutations(range(3)))[(i+j+3*p)%6]
                                for modo in ordem:
                                    rodar(srv, recuo, p, i+1, intervalo, modo, janela, caso, d4, dh)
        finally:
            srv.shutdown()


if __name__ == "__main__":
    main()
