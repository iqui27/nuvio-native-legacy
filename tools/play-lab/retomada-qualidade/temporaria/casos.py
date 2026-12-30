"""Comparação controlada de novos links e links anteriores ao experimento."""
import http.server
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import threading

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import simular

VELHA = "/origem.mp4?token=velho"
NOVA = "/origem.mp4?token=novo"
OUTRA = "/outra.mp4"


def executar(binario, porta, maxima, raiz):
    def rodada(fase, caso, pasta):
        vencidas = set() if fase == "inicial" else {VELHA}
        if caso == "indisponivel":
            vencidas.add(OUTRA)
        simular.VENCIDAS = vencidas
        simular.COPIAS = {VELHA, NOVA, OUTRA, "/hd.mp4"} - vencidas
        p = subprocess.run(
            [binario, fase, caso, str(maxima), str(porta)], timeout=30,
            env=dict(os.environ, NUVIO_DADOS=str(pasta), HOME=str(pasta)),
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        if p.returncode:
            raise RuntimeError(f"{maxima}/{fase}/{caso} ({p.returncode})\n{p.stdout[-3500:]}")
        if fase == "volta":
            linha, = [s for s in p.stdout.splitlines() if s.startswith("TEMP ")]
            print(linha[5:], flush=True)

    inicio = raiz / "inicial"
    inicio.mkdir()
    rodada("inicial", "primeira", inicio)
    recuo = raiz / "recuo"
    shutil.copytree(inicio, recuo)
    rodada("recuo", "automatico", recuo)
    for caso in ("padrao", "mesmo_quadro", "pronta", "sem_4k", "marcada", "indisponivel",
                 "legado_hd", "manual", "edicao", "idioma", "canais", "hdr", "incerta",
                 "lista_trocada", "vencido", "erro_video"):
        alvo = raiz / caso
        shutil.copytree(recuo, alvo)
        rodada("volta", caso, alvo)
        if caso == "erro_video":
            rodada("volta", "apos_erro", alvo)
    for caso in ("legado_4k", "so_sonda", "perfil_trocado", "lista_reposta", "manual_depois"):
        alvo = raiz / caso
        shutil.copytree(inicio, alvo)
        rodada("recuo", caso, alvo)
        rodada("volta", caso, alvo)


def main():
    if {name for _, name in socket.if_nameindex()} != {"lo"}:
        raise RuntimeError("O teste requer rede isolada")
    print("prioridade,caso,origem,ciclo_extra,preparo_antes,preparo_em_curso,"
          "primeira_p,final_p,entregas,retomada_s,marca_4k")
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), simular.Sonda) as servidor:
        threading.Thread(target=servidor.serve_forever, daemon=True).start()
        try:
            for maxima in (0, 1):
                with tempfile.TemporaryDirectory() as pasta:
                    executar(sys.argv[1], servidor.server_port, maxima, Path(pasta))
        finally:
            servidor.shutdown()


if __name__ == "__main__":
    main()
