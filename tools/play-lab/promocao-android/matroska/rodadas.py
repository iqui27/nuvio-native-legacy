"""ABBA e BAAB persistentes. Só uma JVM recebe trabalho de cada vez."""
import argparse
import csv
import os
from pathlib import Path
import re
import subprocess

TIPOS = ("abertura", "lido", "indice", "retorno", "frio")
FASES = ("cab", "indice", "retorno")
CAMPOS = ["bloco", "ordem", "posicao", "lado", "atraso_ms", "tipo",
          "preparo_ns", "cursor", "pos17"]
for fase in FASES:
    CAMPOS += [fase + "_" + k for k in ("pos", "pedido", "resposta", "primeira_ns",
               "leituras", "bytes", "fim_ns", "gets", "escritos")]
CAMPOS += ["pts_us", "tamanho", "sha256", "gets_fechamento", "escritos_fechamento", "inicios_get"]


def iniciar(lado):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC",
         "-XX:TieredStopAtLevel=1", "-Xms48m", "-Xmx256m", "-cp",
         "jvm/" + lado + ":" + os.environ["CLASSPATH_LAB"], "space.nuvio.nativelegacy.MedirMkvKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def medir(p, atraso, tipo):
    p.stdin.write(f"{atraso} {tipo}\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"(-?\d+,){32}[a-f0-9]{64},\d+,\d+,\d+(_\d+)*", linha):
        raise RuntimeError(f"Resposta inválida da JVM em {tipo}/{atraso}")
    return linha.split(",")


def coletar(destino, blocos):
    processos = {lado: iniciar(lado) for lado in "AB"}
    try:
        for tipo in TIPOS:
            for p in processos.values():
                medir(p, 0, tipo)
        with destino.open("x", encoding="ascii", newline="") as arquivo:
            gravar = csv.writer(arquivo, lineterminator="\n")
            gravar.writerow(CAMPOS)
            casos = [(atraso, tipo) for atraso in (0, 200, 650) for tipo in TIPOS]
            for b in range(blocos):
                ordem = ("ABBA", "BAAB")[b % 2]
                for atraso, tipo in casos[4*b:] + casos[:4*b]:
                    for posicao, lado in enumerate(ordem, 1):
                        dados = medir(processos[lado], atraso, tipo)
                        gravar.writerow([b + 1, ordem, posicao, lado, atraso, tipo, *dados])
                        arquivo.flush()
                print("Bloco", b + 1, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        if any(p.wait(timeout=10) != 0 for p in processos.values()):
            raise RuntimeError("Falha no leitor")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destino", type=Path)
    parser.add_argument("--blocos", type=int, default=2, choices=[1, 2, 4])
    args = parser.parse_args()
    coletar(args.destino, args.blocos)
