"""Controles A/B/M, com o DataSpec do carregador progressivo."""
import csv
from pathlib import Path
import sys

from serie import COLUNAS, executar, iniciar, TIPOS


def coletar(destino):
    processos = {lado: iniciar(lado) for lado in "ABM"}
    try:
        for p in processos.values():
            for tipo in TIPOS:
                assert executar(p, (0, tipo, "normal"))[-1] == "ok"
        with destino.open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(COLUNAS)
            casos = [(0, tipo, "normal") for tipo in TIPOS] + [
                (0, "indice", "eco"), (200, "abertura", "normal"), (650, "abertura", "normal")]
            for bloco, ordem in enumerate(("ABM", "MBA"), 1):
                for caso in casos if bloco == 1 else casos[::-1]:
                    for pos, lado in enumerate(ordem, 1):
                        dados = executar(processos[lado], caso)
                        gravar.writerow([bloco, ordem, pos, lado, *caso, *dados])
                        arq.flush()
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            if p.wait(timeout=10):
                raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    coletar(Path(sys.argv[1]))
