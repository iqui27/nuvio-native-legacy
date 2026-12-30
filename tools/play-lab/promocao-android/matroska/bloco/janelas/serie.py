"""Abre e fecha uma origem de loopback por vez. Toda a rede é local e sintética."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

M = 1 << 20
TAMANHOS = {
    "cauda": (2497, M//4-1, M//4, M//4+1, 612132, M-1, M, M+1),
    "miolo": (M-1, M, M+1, M+M//2, 2*M, 2*M+1),
}
CAMPOS = ("rodada ordem posicao lado trecho tamanho atraso_ms perfil tipo "
          "estado erro total inicio pedido conhecido ampliou usou "
          "gets_previos bytes_previos tempo_previo_ns abriu_ns primeiro_ns fim_ns fechou_ns encerrou_ns "
          "bytes sha256 abertos encerrados bytes_eventos gets_ate_fim escritos_ate_fim "
          "gets escritos pico contatos ativos vagas teto_individual_bytes_s faixas").split()
EXTRATOR = ("midia lado total cues cursor pedidos conhecidos usou ampliou primeira_ns primeira_bytes "
            "primeira_sha256 fim_ns video_us audio_us bytes sequencia gets_primeira gets_ultimo "
            "gets escritos pico abertos encerrados vagas faixas").split()


def iniciar(alta=False):
    return subprocess.Popen(
        ["java", "-Djava.net.preferIPv4Stack=true", "-XX:ActiveProcessorCount=1", "-XX:+UseSerialGC",
         "-XX:TieredStopAtLevel=1", "-Xms96m", "-Xmx1024m", "-Dmidia=" + ("alta" if alta else "."),
         "-cp", os.environ["CLASSPATH_LAB"], "space.nuvio.nativelegacy.FaixasKt"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)


def ensaiar(p, campos):
    if campos[0] == "mkv":
        _, lado = campos
        comando = "mkv " + lado
        n = len(EXTRATOR)-2
    else:
        _, _, _, lado, trecho, tamanho, atraso, perfil, tipo = campos
        comando = f"{tamanho} {atraso} {perfil} {trecho} {tipo} {lado}"
        n = len(CAMPOS)-9
    p.stdin.write(comando + "\n")
    p.stdin.flush()
    linha = p.stdout.readline().strip()
    if not re.fullmatch(r"[-0-9a-zA-Z_,]+", linha) or len(linha.split(",")) != n:
        raise RuntimeError("Retorno inesperado " + comando)
    return linha.split(",")


def lado(trecho):
    return "H1" if trecho == "cauda" else "H2"


def elegivel(trecho, tamanho):
    if trecho == "cauda":
        return M//4 < tamanho <= M
    return M < tamanho <= 2*M


def regulares():
    casos = [(trecho, n, atraso, perfil) for trecho, tamanhos in TAMANHOS.items()
             for n in tamanhos for atraso in (25, 350) for perfil in ("normal", "limitada")]
    for rodada, ordem in ((1, "NHHN"), (2, "HNNH")):
        for trecho, n, atraso, perfil in (casos if rodada == 1 else reversed(casos)):
            if rodada == 2 and not elegivel(trecho, n):
                continue
            for pos, op in enumerate(ordem, 1):
                yield (rodada, ordem, pos, "N" if op == "N" else lado(trecho),
                       trecho, n, atraso, perfil, "normal")


def controles():
    for rodada, (atraso, perfil, ordem) in enumerate(((25, "normal", "NH"), (350, "limitada", "HN")), 1):
        for trecho, n in (("cauda", 612132), ("miolo", M+1)):
            for tipo in ("desconhecido", "mutavel", "com_chave", "curta", "curtas", "truncada", "offset",
                         "tamanho", "sem_range", "versao", "cancelar", "sem_consumo"):
                for pos, op in enumerate(ordem, 1):
                    yield (rodada, ordem, pos, "N" if op == "N" else lado(trecho),
                           trecho, n, atraso, perfil, tipo)
        for tipo in ("aberta", "legado"):
            for n in (2497, 200*1024, 612132):
                for pos, op in enumerate(ordem, 1):
                    yield (rodada, ordem, pos, "N" if op == "N" else "H1",
                           "cauda", n, atraso, perfil, tipo)


def extrator():
    for midia in ("regular", "alta"):
        for op in ("N", "H1", "H2"):
            yield midia, op


def encerrar(p):
    p.stdin.close()
    if p.wait(timeout=10):
        raise RuntimeError("Falha na JVM")


def medir(destino):
    if destino == "mkv.csv":
        with Path(destino).open("x", encoding="ascii", newline="") as arquivo:
            tabela = csv.writer(arquivo, lineterminator="\n")
            tabela.writerow(EXTRATOR)
            for midia in ("regular", "alta"):
                p = iniciar(midia == "alta")
                try:
                    for m, op in extrator():
                        if midia == m:
                            tabela.writerow([m, op, *ensaiar(p, ("mkv", op))])
                            arquivo.flush()
                finally:
                    encerrar(p)
        return
    p = iniciar()
    try:
        for trecho in TAMANHOS:
            for op in ("N", lado(trecho)):
                n = 612132 if trecho == "cauda" else M+1
                r = ensaiar(p, (0, "x", 0, op, trecho, n, 0, "normal", "normal"))
                print("Aquecimento", op, trecho, *r[:8], *r[23:27], flush=True)
        if destino == "--verificar":
            return
        with Path(destino).open("x", encoding="ascii", newline="") as arquivo:
            tabela = csv.writer(arquivo, lineterminator="\n")
            tabela.writerow(CAMPOS)
            for i, dados in enumerate(controles() if destino == "controles.csv" else regulares(), 1):
                tabela.writerow([*dados, *ensaiar(p, dados)])
                arquivo.flush()
                if i % 16 == 0:
                    print(destino, i, "sessões", flush=True)
    finally:
        encerrar(p)


if __name__ == "__main__":
    medir(sys.argv[1])
