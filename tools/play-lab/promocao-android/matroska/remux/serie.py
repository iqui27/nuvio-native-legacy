"""Comparação cruzada de dois MKVs físicos com a mesma revisão B do leitor."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

CAMPOS = ("bloco ordem posicao lado atraso_ms tipo total cues cluster alvo_us destino mapa_us "
          "preparo_ns primeira_ns amostra_ns bytes pts_us tamanho sha256 saltos posicoes "
          "consumos gets escritos gets_fechamento escritos_fechamento faixas").split()
CASOS = [(a, t) for a in (0, 200, 650) for t in ("frio", "abertura")]


def iniciar(arquivo):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-Dlab.arquivo=" + arquivo,
         "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC", "-XX:TieredStopAtLevel=1",
         "-Xms48m", "-Xmx256m", "-cp", os.environ["CLASSPATH_LAB"],
         "space.nuvio.nativelegacy.MedirFisicoKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def executar(p, atraso, tipo):
    p.stdin.write(f"{atraso} {tipo}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-f_,;]+", linha) or linha.count(";") != 3:
        raise RuntimeError(f"Resposta inesperada em {atraso}/{tipo}")
    return [fase.split(",") for fase in linha.split(";")]


def serie(destino):
    processos = {"T": iniciar("final"), "F": iniciar("frente")}
    try:
        for p in processos.values():
            for tipo in ("frio", "abertura"):
                executar(p, 0, tipo)
        with destino.open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow(CAMPOS)
            for b, ordem in enumerate(("TFFT", "FTTF"), 1):
                casos = CASOS if b == 1 else CASOS[3:] + CASOS[:3]
                for atraso, tipo in casos:
                    for pos, lado in enumerate(ordem, 1):
                        for fase in executar(processos[lado], atraso, tipo):
                            gravar.writerow([b, ordem, pos, lado, atraso, tipo, *fase])
                        arq.flush()
                print("Bloco", b, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            if p.wait(timeout=10):
                raise RuntimeError("Falha na JVM")


if __name__ == "__main__":
    serie(Path(sys.argv[1]))
