"""Série B/M com prefixo, respostas curtas e controle adicional de 206 inválido."""
import csv
from pathlib import Path
import re
import sys

if not Path(__file__).with_name("rodadas.py").is_file():
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from rodadas import CAMPOS, TIPOS, iniciar

COLUNAS = CAMPOS[:6] + ["perfil"] + CAMPOS[6:] + [
    "serial_bytes", "serial_leituras", "evento_bytes", "eventos_abertos", "excedentes", "estado"]
PAUSAS = (2, 4, 256, 759, 760, 4096)
CASOS = ([(atraso, tipo, "normal") for atraso in (0, 200) for tipo in TIPOS]
         + [(650, "abertura", "normal"), (200, "abertura", "lento")]
         + [(50, "abertura", f"pausa{n}") for n in PAUSAS])


def executar(p, caso):
    p.stdin.write(" ".join(map(str, caso)) + "\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"(-?\d+,){32}([a-f0-9]{64}|semamostra),\d+,\d+,\d+(_\d+)*(,-?\d+){5},[A-Za-z]+", linha):
        raise RuntimeError(f"Resposta inesperada em {caso}")
    return linha.split(",")


def serie(destino):
    processos = {lado: iniciar(lado) for lado in "BMA"}
    try:
        for p in processos.values():
            for tipo in TIPOS:
                assert executar(p, (0, tipo, "normal"))[-1] == "ok"
        with destino.open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(COLUNAS)
            for bloco, ordem in enumerate(("BMMB", "MBBM"), 1):
                casos = CASOS if bloco == 1 else CASOS[7:] + CASOS[:7]
                for caso in casos + [(0, tipo, "eco") for tipo in TIPOS]:
                    lados = ("ABM" if bloco == 1 else "MBA") if caso[2] == "eco" else ordem
                    for pos, lado in enumerate(lados, 1):
                        dados = executar(processos[lado], caso)
                        gravar.writerow([bloco, lados, pos, lado, *caso, *dados])
                        arq.flush()
                print("Bloco", bloco, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            if p.wait(timeout=10):
                raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    serie(Path(sys.argv[1]))
