"""Controles de mudança de sessão, lista e imagem. Novas tentativas são contadas e barradas no C."""
from http.server import ThreadingHTTPServer
from pathlib import Path
from comparar import HTTP, HD, UHD, dados, chamar, ABANDONOS, MUDANCAS
import re
import shutil
import socket
import tempfile
import threading
import time

COLUNAS = (
    "alteracao_us decisao_us fim_4k_us fim_hd_us entrega_us recuo_us status_4k erro_4k http_hd "
    "sem_url tardia descartes entregas altura folha tentativa_hd tentativa_4k manual marca_hd marca_4k"
).split()


def executar(srv, pasta, prioridade, momento, caso):
    rec = srv.rodada = {"caso": "dupla", "atraso4": 260 if momento == 0 else 0,
                        "atrasoh": 0 if momento == 0 else 260, "pedidos": []}
    args = ["./conflitos404", caso, str(srv.server_port), str(prioridade), str(momento)]
    with tempfile.TemporaryDirectory(dir=pasta.parent) as sub:
        p = shutil.copytree(pasta, Path(sub) / "dados")
        out = chamar(args, p)
    limite = time.monotonic() + 2
    while any(not x[5] for x in rec["pedidos"]) and time.monotonic() < limite:
        time.sleep(.002)
    assert not srv.falhas and all(x[5] for x in rec["pedidos"])
    pedidos = rec["pedidos"]
    get = [x for x in pedidos if x[0] == "GET"]
    head = [x for x in pedidos if x[:3] == ["HEAD", "/", None]]
    assert len(get) + len(head) == len(pedidos) and [x[1] for x in get].count(HD) == 1
    assert [x[1] for x in get].count(UHD) == len(get) - 1 <= 1
    assert not sum(x[3] for x in get)
    linha, = [x[4:] for x in out.splitlines() if x.startswith("LAB ")]
    assert re.fullmatch(r"-?\d+(,-?\d+){19}", linha)
    r = dict(zip(COLUNAS, map(int, linha.split(","))))
    assert r["http_hd"] == 404
    assert r["entregas"] == int(r["altura"] == 1080)
    if caso in ABANDONOS:
        assert not r["folha"] and not r["entregas"]
    if caso == "manual_apos":
        assert r["manual"]
    print(("equilibrio","maxima")[prioridade], momento, caso, linha, len(get), len(head), sep=",", flush=True)


def main():
    assert __debug__ and {n for _,n in socket.if_nameindex()} == {"lo"}
    print("prioridade,momento,caso," + ",".join(COLUNAS) + ",get_total,head_raiz", flush=True)
    with ThreadingHTTPServer(("127.0.0.1", 0), HTTP) as srv:
        srv.rodada = None
        srv.falhas = []
        threading.Thread(target=srv.serve_forever, daemon=True).start()
        try:
            for p in (0, 1):
                with tempfile.TemporaryDirectory() as raiz:
                    pasta = dados(srv, p, Path(raiz))
                    for momento in (0, 1, 2):
                        for caso in (ABANDONOS + MUDANCAS if momento != 2 else MUDANCAS + ["inalterada","imagem"]):
                            executar(srv, pasta, p, momento, caso)
        finally:
            srv.shutdown()


if __name__ == "__main__":
    main()
