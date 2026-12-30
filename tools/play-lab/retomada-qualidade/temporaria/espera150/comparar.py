"""Um HTTP de loopback, sem decodificação ou resolução de conteúdo."""
import http.server
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import simular

VELHA = "/origem.mp4?token=velho"
NOVA = "/origem.mp4?token=novo"
OUTRA = "/outra.mp4"
HD = "/hd.mp4"
CONTROLES = ("manual", "antigo", "edicao", "sem_4k", "marcada")
CENARIOS = [("resposta", d) for d in (0, 80, 140, 180, 400)] + [
    ("erro", 80), ("aviso", 0), ("voltar", 400), ("atualizada", 400),
]


class Servidor(simular.Sonda):
    def do_GET(self):
        r = self.server.rodada
        if r is None:
            return super().do_GET()
        r["pedidos"].append((self.command, self.path, self.headers.get("Range")))
        if self.command == "HEAD" and self.path == "/":
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        if self.path != OUTRA:
            return super().do_GET()
        time.sleep(r["atraso"] / 1000)
        try:
            if r["caso"] == "erro":
                self.send_response(404)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            self.send_response(206)
            self.send_header("Content-Length", "128")
            self.send_header("Content-Range", "bytes 0-127/65536")
            self.send_header("Content-Type", "video/mp4")
            self.end_headers()
            prefixo = b"html" if r["caso"] == "aviso" else b"ftyp"
            self.wfile.write(b"\x00\x00\x00\x18" + prefixo + bytes(120))
        except (ConnectionResetError, BrokenPipeError):
            pass

    do_HEAD = do_GET


def chamar(comando, raiz):
    p = subprocess.run(
        comando, timeout=20, env=dict(os.environ, HOME=str(raiz), NUVIO_DADOS=str(raiz)),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    )
    if p.returncode:
        raise RuntimeError(f"{comando[1:]} ({p.returncode})\n{p.stdout[-2500:]}")
    return p.stdout


def executar(servidor, prioridade, raiz, repeticoes):
    porta = str(servidor.server_port)
    servidor.rodada = None
    recuo = raiz / "recuo"
    recuo.mkdir()
    simular.VENCIDAS = set()
    simular.COPIAS = {VELHA, NOVA, OUTRA, HD}
    chamar([sys.argv[1], "inicial", "primeira", str(prioridade), porta], recuo)
    simular.VENCIDAS = {VELHA}
    simular.COPIAS.remove(VELHA)
    chamar([sys.argv[1], "recuo", "automatico", str(prioridade), porta], recuo)

    def medir(i, intervalo, caso, atraso, modo):
        rodada = {"caso": caso, "atraso": atraso, "pedidos": []}
        servidor.rodada = rodada
        with tempfile.TemporaryDirectory(dir=raiz) as sub:
            inicio = shutil.copytree(recuo, Path(sub) / "dados")
            saida = chamar([sys.argv[2], caso, porta, str(modo), str(intervalo),
                            str(prioridade)], inicio)
        linha, = [s[6:] for s in saida.splitlines() if s.startswith("PRAZO ")]
        altura, entregas, dt, io, volta, cancelar, status, erro, retorno = map(int, linha.split(","))
        assert retorno >= dt
        provar = bool(modo and caso not in CONTROLES)
        pedidos = [p for p in rodada["pedidos"] if p[0] == "GET"]
        cabecalhos = rodada["pedidos"].count(("HEAD", "/", None))
        assert len(rodada["pedidos"]) == len(pedidos) + cabecalhos
        if provar:
            assert pedidos == [("GET", OUTRA, "bytes=0-127")], (caso, pedidos)
            if caso == "voltar":
                assert (altura, entregas, dt) == (0, 0, -1) and volta >= 40000 and cancelar >= 0
            elif caso in ("erro", "aviso") or atraso >= 180:
                assert altura == 1080, (caso, linha)
            elif atraso < 140:
                assert altura == 2160, (caso, linha)
            if altura == 2160:
                assert io < 150000 and status == 206 and erro == 0
        else:
            assert altura == 1080 and len(pedidos) == 1 and pedidos[0][:2] == ("GET", HD), (caso, pedidos)
        print("maxima" if prioridade else "equilibrio", i, intervalo, caso, atraso,
              150 if modo else 0, linha, int(not provar), int(provar), cabecalhos, sep=",", flush=True)

    for intervalo in (16667, 1000):
        for i in range(1, repeticoes + 1):
            for caso, atraso in CENARIOS:
                for modo in ((0, 1) if i % 2 else (1, 0)):
                    medir(i, intervalo, caso, atraso, modo)
    for caso in CONTROLES:
        for modo in (0, 1):
            medir(1, 16667, caso, 0, modo)


def main():
    if {n for _, n in socket.if_nameindex()} != {"lo"}:
        raise RuntimeError("O teste requer rede isolada")
    repeticoes = int(os.environ.get("REPETICOES", "1"))
    assert repeticoes > 0
    print("prioridade,n,intervalo_us,caso,atraso_ms,orcamento_ms,altura,entregas,"
          "entrega_us,io_us,voltar_us,liberacao_us,status,erro,retorno_us,get_hd,get_4k,head_raiz")
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Servidor) as servidor:
        servidor.rodada = None
        threading.Thread(target=servidor.serve_forever, daemon=True).start()
        try:
            for prioridade in (0, 1):
                with tempfile.TemporaryDirectory() as pasta:
                    executar(servidor, prioridade, Path(pasta), repeticoes)
        finally:
            servidor.shutdown()


if __name__ == "__main__":
    main()
