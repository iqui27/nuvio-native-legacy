"""Pares entre o leitor B e a variante de laboratório J."""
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


def executar(processo, cenario):
    processo.stdin.write(" ".join(map(str, cenario)) + "\n")
    processo.stdin.flush()
    linha = processo.stdout.readline().strip()
    if not re.fullmatch(r"(-?\d+,){16}[A-Za-z0-9_]+", linha):
        raise RuntimeError("Resposta inesperada da JVM")
    return linha.split(",")


def cenarios():
    for taxa in (16384, 2048):
        for ms in (0, 200, 650):
            yield "continuo", ms, "adocao", taxa, taxa, "normal"
    yield "continuo", 200, "adocao", 512, 16384, "normal"
    yield "continuo", 200, "frio", 16384, 16384, "normal"
    for modo in ("salto", "cabecalho", "indice", "cancelar"):
        yield modo, 200, "adocao", 16384, 16384, "normal"
    for condicao in ("rede", "semrange", "desconhecido", "invalido", "curto"):
        yield "controle", (0 if condicao in ("invalido", "curto") else 200), "adocao", 16384, 16384, condicao


def rodar(destino):
    processos = {lado: iniciar(lado) for lado in "BJ"}
    try:
        for lado, p in processos.items():
            for modo in ("continuo", "salto", "cabecalho", "indice", "cancelar"):
                dado = executar(p, (modo, 0, "adocao", 16384, 16384, "normal"))
                if dado[-1] != "ok":
                    raise RuntimeError("Falha no aquecimento " + str((modo, lado, dado[-1])))
        with destino.open("x", encoding="ascii", newline="") as f:
            gravar = csv.writer(f, lineterminator="\n")
            gravar.writerow("bloco,ordem,posicao,lado,caso,atraso_ms,tipo,serial_kib_s,range_kib_s,condicao,"
                            "antes_ns,primeira_ns,prefixo_ns,util_ns,entregues,gets,gets_primeira,offset_segundo,"
                            "interrompidos,enviados,gets_fechamento,enviados_fechamento,bloco_ns,gets_bloco,"
                            "bytes_bloco,ativos_final,estado".split(","))
            for bloco, ordem in enumerate(("BJJB", "JBBJ"), 1):
                grade = list(cenarios())
                if bloco == 2:
                    grade = grade[7:] + grade[:7]
                for cenario in grade:
                    for posicao, lado in enumerate(ordem, 1):
                        dados = executar(processos[lado], cenario)
                        gravar.writerow([bloco, ordem, posicao, lado, *cenario, *dados])
                        f.flush()
                        if dados[-1] != "ok":
                            print(bloco, lado, cenario, dados[-1], flush=True)
                print("Bloco", bloco, "concluído", flush=True)
    finally:
        for p in processos.values():
            p.stdin.close()
        for p in processos.values():
            try:
                p.wait(timeout=10)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destino", type=Path)
    args = parser.parse_args()
    rodar(args.destino)
