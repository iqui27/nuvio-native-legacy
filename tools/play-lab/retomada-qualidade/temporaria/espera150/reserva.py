"""Dois links sintéticos vencidos com decisão de recuo em tempo injetado."""
import http.server
from pathlib import Path
import shutil
import socket
import sys
import tempfile
import threading

from comparar import HD, VELHA, NOVA, OUTRA, Servidor, chamar, simular


def testar(servidor, prioridade, raiz):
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
    simular.VENCIDAS.update([OUTRA, HD])
    simular.COPIAS = {NOVA}
    for modo in (0, 1):
        dados = shutil.copytree(recuo, raiz / str(modo))
        servidor.rodada = {"caso": "erro", "atraso": 0, "pedidos": []}
        saida = chamar([sys.argv[2], porta, str(modo), str(prioridade)], dados)
        linha, = [s[8:] for s in saida.splitlines() if s.startswith("RESERVA ")]
        leituras = [p for metodo, p, _ in servidor.rodada["pedidos"] if metodo == "GET"]
        assert leituras == ([OUTRA] if modo else [HD]), leituras
        print(linha, leituras.count(HD), leituras.count(OUTRA), sep=",", flush=True)


if __name__ == "__main__":
    assert {nome for _, nome in socket.if_nameindex()} == {"lo"}
    print("prioridade,orcamento_ms,sonda_hd,recua_150,recua_30000,recua_30001,"
          "recua_com_erro_150,get_hd,get_4k")
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Servidor) as servidor:
        servidor.rodada = None
        threading.Thread(target=servidor.serve_forever, daemon=True).start()
        try:
            for prioridade in (0, 1):
                with tempfile.TemporaryDirectory() as pasta:
                    testar(servidor, prioridade, Path(pasta))
        finally:
            servidor.shutdown()
