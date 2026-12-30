"""Série cruzada com processo persistente por lado e relógio monotônico do leitor."""
import argparse
import csv
import os
from pathlib import Path
import re
import subprocess


def iniciar(lado):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC",
         "-XX:TieredStopAtLevel=1", "-Xms48m", "-Xmx220m", "-cp",
         "jvm/" + lado + ":" + os.environ["CLASSPATH_LAB"], "space.nuvio.nativelegacy.MedirKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def executar(processo, caso, atraso, tipo):
    processo.stdin.write(f"{caso} {atraso} {tipo}\n")
    processo.stdin.flush()
    linha = processo.stdout.readline().strip()
    if not re.fullmatch(r"(-?\d+,){12}[A-Za-z0-9_]+", linha):
        raise RuntimeError("Resultado inesperado da JVM")
    return linha.split(",")


def coletar(caminho, blocos):
    processos = {lado: iniciar(lado) for lado in "AB"}
    try:
        casos = ("continuo", "salto", "indice")
        tipos = ("adocao", "frio")
        for caso in casos:
            for tipo in tipos:
                for p in processos.values():
                    if executar(p, caso, 0, tipo)[-1] != "ok":
                        raise RuntimeError("Erro no aquecimento")
        with caminho.open("x", encoding="ascii", newline="") as arq:
            gravar = csv.writer(arq, lineterminator="\n")
            gravar.writerow("bloco,ordem,posicao,lado,caso,atraso_ms,tipo,antes_ns,primeira_ns,"
                            "prefixo_ns,util_ns,entregues,gets,gets_primeira,offset_segundo,"
                            "interrompidos,enviados,gets_fechamento,enviados_fechamento,estado".split(","))
            cenarios = [(caso, atraso, tipo) for atraso in (0, 200, 650)
                        for caso in casos for tipo in tipos]
            for b in range(blocos):
                grade = cenarios[5*b:] + cenarios[:5*b]
                for caso, atraso, tipo in grade:
                    ordem = ("ABBA", "BAAB")[b % 2]
                    for posicao, lado in enumerate(ordem, 1):
                        dados = executar(processos[lado], caso, atraso, tipo)
                        gravar.writerow([b + 1, ordem, posicao, lado, caso, atraso, tipo, *dados])
                        arq.flush()
                        if dados[-1] != "ok":
                            print("Falha", b + 1, lado, caso, atraso, tipo, dados[-1], flush=True)
                print("Bloco concluído", b + 1, flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
            if p.wait(timeout=10):
                raise RuntimeError("JVM finalizada com erro")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destino", type=Path)
    parser.add_argument("--blocos", type=int, default=4, choices=[1, 2, 4])
    args = parser.parse_args()
    coletar(args.destino, args.blocos)
