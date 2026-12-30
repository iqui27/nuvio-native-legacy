"""Mesmos prefixos e um quarto tratamento exclusivo para o status HTTP 404."""
import re
import shutil
import socket
import sys
import tempfile
import threading
import time
from pathlib import Path
from http.server import ThreadingHTTPServer
from comparar import HTTP, HD, UHD, dados, chamar, ABANDONOS, MUDANCAS, INVALIDOS, RESTRITOS
import comparar

MODOS = comparar.MODOS + ["confirmada"]
CAMPOS = comparar.CAMPOS + "http_hd sem_url dupla404 descartes voltas saida_us extras".split()
PARES = comparar.PARES + [
    ("dupla", 0, 30), ("dupla", 0, 180), ("hd_antes_404", 135, 0),
    ("hd_500", 55, 0), ("erro4", 0, 70),
]
CONTROLES = ([(k, 0, 70) for k in INVALIDOS] +
             [(k, 180, 180) for k in ABANDONOS + MUDANCAS] +
             [(k, 0, 0) for k in RESTRITOS])


class HTTP404(HTTP):
    def send_response(self, code, message=None):
        if code == 404 and self.path == HD and self.server.rodada and self.server.rodada["forcar500"]:
            code = 500
        return super().send_response(code, message)


def rodar(srv, recuo, prioridade, i, intervalo, modo, janela, caso, d4, dh):
    prova = caso not in RESTRITOS
    srv.rodada = r = {"caso": "hd_antes_404" if caso == "hd_500" else caso,
                      "atraso4": d4, "atrasoh": dh, "pedidos": [], "forcar500": caso == "hd_500"}
    with tempfile.TemporaryDirectory(dir=recuo.parent) as sub:
        pasta = shutil.copytree(recuo, Path(sub) / "dados")
        args = ["./medir404", caso, srv.server_port, modo, intervalo, prioridade, janela, int(prova)]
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
    assert re.fullmatch(r"-?\d+(,-?\d+){31}", linha)
    amostra = dict(zip(CAMPOS, map(int, linha.split(","))))
    altura = amostra["altura"]
    hd = [x for x in r["pedidos"] if x[0] == "GET" and x[1] == HD]
    uhd = [x for x in r["pedidos"] if x[0] == "GET" and x[1] == UHD]
    cab = [x for x in r["pedidos"] if x[:3] == ["HEAD", "/", None]]
    assert len(r["pedidos"]) == len(hd) + len(uhd) + len(cab)
    usa = modo and prova
    assert len(hd) == int(altura == 1080 or (modo >= 2 and prova)), (modo, caso, len(hd), altura)
    assert len(uhd) <= int(usa)
    if altura == 2160:
        assert len(uhd) == 1 and amostra["ok_4k"]
        assert amostra["fim_4k_us"] < janela * 1000
    if caso in RESTRITOS:
        assert altura == 1080 and not uhd
    if caso in ABANDONOS:
        assert altura == (0 if modo else 1080)
    if caso in MUDANCAS + INVALIDOS or caso in ("erro4", "atrasada", "tardia"):
        assert altura == 1080
    assert amostra["extras"] == 0
    if amostra["sem_url"]:
        assert modo == 3 and amostra["http_hd"] == 404 and not altura
        assert amostra["voltas"] == 120 and amostra["recuo_us"] >= 0
        assert amostra["saida_us"] >= amostra["recuo_us"]
        assert amostra["descartes"] == 1 + amostra["dupla404"]
    if caso in ("dupla", "dupla_tardia"):
        assert amostra["sonda_hd"] == 3 and amostra["recuo_us"] >= 0
        if modo == 3 and amostra["fim_hd_us"] < amostra["decisao_us"]:
            assert amostra["sem_url"]
        if altura == 1080:
            assert all(amostra[k] == 1 for k in ("r150","r30000","r30001","e150"))
    if modo == 3 and amostra["http_hd"] == 404 and amostra["ok_4k"] and amostra["fim_4k_us"] < janela * 1000:
        assert altura == 2160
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
    grupo, n = sys.argv[1], int(sys.argv[2])
    print("prioridade,n,intervalo_us,caso,d4_ms,dh_ms,modo,janela_ms," +
          ",".join(CAMPOS) + ",get_hd,get_4k,head_raiz,envio_hd,envio_4k,interrompidos,"
          "cab_pedido_hd,cab_resposta_hd,cab_pedido_4k,cab_resposta_4k", flush=True)
    with ThreadingHTTPServer(("127.0.0.1", 0), HTTP404) as srv:
        srv.rodada = None
        srv.falhas = []
        threading.Thread(target=srv.serve_forever, daemon=True).start()
        try:
            for p in ((0,) if grupo == "piloto" else (0,1)):
                with tempfile.TemporaryDirectory() as raiz:
                    recuo = dados(srv, p, Path(raiz))
                    if grupo == "piloto":
                        rodadas = [(16667, [PARES[j] for j in (11, 8, 9, 12, 13, 14, 15, 16, 0, 2)])]
                    elif grupo == "controles":
                        rodadas = [(16667, CONTROLES)]
                    elif grupo == "pares":
                        rodadas = [(16667, PARES), (1000, PARES)]
                    else:
                        raise ValueError(grupo)
                    for intervalo, casos in rodadas:
                        for i in range(n):
                            for j, (caso, d4, dh) in enumerate(casos):
                                ordem = [(i+j+k+2*p)%4 for k in range(4)]
                                for modo in ([3] if grupo == "piloto" else ordem):
                                    rodar(srv, recuo, p, i+1, intervalo, modo, 100, caso, d4, dh)
        finally:
            srv.shutdown()


if __name__ == "__main__":
    main()
