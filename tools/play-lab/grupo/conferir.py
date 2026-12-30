"""Confere o custo do casamento de grupo, sem player, compilação ou rede."""

from collections import Counter, defaultdict
import csv
from itertools import permutations, product
from statistics import median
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


def conferir(linhas, tempo=False):
    rodadas = 6 if tempo else 3
    sequencias = defaultdict(dict)
    for r in linhas:
        v, m = r["versao"], r["modo"]
        lg, n, rodada, ordem, i, cpu = (
            int(r[k]) for k in ("lg", "total", "rodada", "ordem", "indice", "cpu_ns")
        )
        if v not in VERSOES or ordem not in (1, 2, 3) or cpu <= 0:
            raise ValueError("Versão, ordem ou tempo inválido")
        indice, consultas = esperado(v, lg, m, n)
        if i != indice or r["consultas"] != ("" if tempo else str(consultas)):
            raise ValueError(f"Escolha ou custo divergente em {v}, regra LG {lg}, {m}, {n} itens")
        trio = sequencias[lg, m, n, rodada]
        if ordem in trio or v in trio.values():
            raise ValueError("Uma escolha foi repetida")
        trio[ordem] = v
    grupos = list(product(range(2), MODOS, TAMANHOS))
    if set(sequencias) != {(*g, r) for g in grupos for r in range(1, rodadas + 1)}:
        raise ValueError("Combinação ausente ou inesperada")
    for g in grupos:
        trios = [sequencias[(*g, r)] for r in range(1, rodadas + 1)]
        if any(len(t) != 3 for t in trios):
            raise ValueError("Trio incompleto")
        ordens = [tuple(t[k] for k in (1, 2, 3)) for t in trios]
        if tempo and Counter(ordens) != Counter(permutations(VERSOES)):
            raise ValueError("Uma permutação de tempo faltou")
        if not tempo and any(set(col) != set(VERSOES) for col in zip(*ordens)):
            raise ValueError("Rotação de contagem incompleta")


def ler(nome, colunas=COLUNAS):
    with Path(__file__).with_name(nome).open(encoding="ascii", newline="") as arq:
        leitor = csv.DictReader(arq)
        if leitor.fieldnames != colunas:
            raise ValueError("Cabeçalho inesperado")
        return list(leitor)


def resumir(tempos):
    ns = {(int(r["lg"]), r["modo"], int(r["total"]), r["versao"], int(r["rodada"])): int(r["cpu_ns"])
          for r in tempos}
    for lg, modo, total in product(range(2), MODOS, TAMANHOS):
        antes, meio, fim = [[ns[lg, modo, total, v, r] for r in range(1, 7)] for v in VERSOES]
        deltas = [f - a for a, f in zip(antes, fim)]
        yield lg, modo, total, *(median(g) / 1e6 for g in (antes, meio, fim, deltas)), sum(d < 0 for d in deltas)


if __name__ == "__main__":
    mesmas = ler("controle-b4.csv", ["lg", "modo", "total", "indice_f919974d9", "indice_b4f5a3d97"])
    chaves = {(int(r["lg"]), r["modo"], int(r["total"])) for r in mesmas}
    if len(chaves) != len(mesmas) or chaves != set(product(range(2), MODOS, TAMANHOS)):
        raise ValueError("Controle de troca de elegibilidade incompleto")
    for r in mesmas:
        indice, _ = esperado(VERSOES[-1], int(r["lg"]), r["modo"], int(r["total"]))
        if not r["indice_f919974d9"] == r["indice_b4f5a3d97"] == str(indice):
            raise ValueError("O controle de troca de elegibilidade mudou a escolha")
    receita = ler("receita-b4.csv", COLUNAS[3:])
    if len(receita) != len(chaves):
        raise ValueError("Receita incompleta")
    for r in receita:
        chave = (int(r["lg"]), r["modo"], int(r["total"]))
        if chave not in chaves or int(r["cpu_ns"]) <= 0:
            raise ValueError("Receita repetida ou medição inválida")
        chaves.remove(chave)
        if (int(r["indice"]), int(r["consultas"])) != esperado(VERSOES[-1], *chave):
            raise ValueError("A receita alterou a escolha ou o número de consultas")
    with Path(__file__).with_name("ordem-lg").joinpath("tempos.csv").open(encoding="ascii", newline="") as arquivo:
        ordem_lg = list(csv.DictReader(arquivo))
    modos_lg = ("mkv", "um_mp4", "variado", "um_mkv", "mp4")
    esperado_lg = {(modo, n) for modo in modos_lg for n in (16, 64, 128, 512)}
    for r in ordem_lg:
        modo, n = r["modo"], int(r["total"])
        esperado_lg.remove((modo, n))
        mp4 = (0, 1, (n + 1) // 3, n - 1, n)[modos_lg.index(modo)]
        if mp4 != int(r["mp4"]) or not 0 <= int(r["mudancas"]) <= mp4:
            raise ValueError("Composição de MP4 inconsistente")
        if min(int(r[k]) for k in ("original_cpu_ns", "alternativa_cpu_ns")) <= 0:
            raise ValueError("Tempo de CPU inválido")
    if esperado_lg:
        raise ValueError("Controle de ordenação da LG incompleto")
    serie = ler("consultas.csv")
    conferir(serie)
    print(f"{len(serie)} escolhas e contagens conferidas")
    for lg, modo in product(range(2), MODOS):
        print(f"LG={lg}", modo, 128, *(esperado(v, lg, modo, 128)[1] for v in VERSOES))
    tempos = ler("tempos.csv")
    conferir(tempos, tempo=True)
    print(f"{len(tempos)} escolhas em ordem alternada, CPU em ms por chamada")
    for lg, modo, n, a, b, c, d, ganhou in resumir(tempos):
        print(f"LG={lg} {modo:8} {n:3} {a:8.3f} {b:8.3f} {c:8.3f} {d:+8.3f} {ganhou}/6")
