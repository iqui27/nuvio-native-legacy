"""Confere o custo do casamento de grupo, sem player, compilação ou rede."""

from collections import Counter
import csv
from itertools import product
from pathlib import Path


VERSOES = ("909d5dbda", "53c159803", "f919974d9")
MODOS = ("mkv", "mp4", "vizinho", "misto")
TAMANHOS = (4, 16, 64, 128)
COLUNAS = "versao,rodada,ordem,lg,modo,total,indice,consultas,cpu_ns".split(",")


def esperado(versao, lg, modo, n):
    """Consultas de grupo das candidatas + n por comparação com a lista toda."""
    candidatas = 1 if modo == "vizinho" else n
    indice = n - 1 if modo == "vizinho" or (lg and modo == "misto") else 0
    if versao == VERSOES[0]:
        comparacoes = candidatas
    elif not lg or modo == "mp4":
        comparacoes = 0
    elif versao == VERSOES[1]:
        comparacoes = candidatas - (modo == "misto")
    else:
        comparacoes = 1
    return indice, candidatas + n * comparacoes


def conferir(linhas):
    chaves = Counter()
    ordens = Counter()
    turnos = Counter()
    for r in linhas:
        v, m = r["versao"], r["modo"]
        lg, n, rodada, ordem, i, consultas, cpu = (
            int(r[k]) for k in ("lg", "total", "rodada", "ordem", "indice", "consultas", "cpu_ns")
        )
        if cpu < 0 or (i, consultas) != esperado(v, lg, m, n):
            raise ValueError(f"Escolha ou custo divergente em {v}, regra LG {lg}, {m}, {n} itens")
        chaves[v, lg, m, n, rodada] += 1
        ordens[ordem, lg, m, n, rodada] += 1
        turnos[v, lg, m, n, ordem] += 1
    lotes = (range(2), MODOS, TAMANHOS, range(1, 4))
    completas = Counter(product(VERSOES, *lotes))
    if chaves != completas or turnos != completas or ordens != Counter(product(range(1, 4), *lotes)):
        raise ValueError("Há uma combinação ausente, repetida ou fora da rotação prevista")


if __name__ == "__main__":
    with Path(__file__).with_name("consultas.csv").open(encoding="ascii", newline="") as arq:
        leitor = csv.DictReader(arq)
        if leitor.fieldnames != COLUNAS:
            raise ValueError("Cabeçalho inesperado")
        serie = list(leitor)
    conferir(serie)
    print(f"{len(serie)} escolhas e contagens conferidas")
    for lg, modo in product(range(2), MODOS):
        print(f"LG={lg}", modo, 128, *(esperado(v, lg, modo, 128)[1] for v in VERSOES))
