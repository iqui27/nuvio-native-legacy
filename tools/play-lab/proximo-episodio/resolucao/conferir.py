#!/usr/bin/env python3
"""Valida todas as rotas, inclusive as falhas históricas, sem executar o app."""

import csv
import hashlib
import sys
from collections import Counter
from itertools import permutations, product
from pathlib import Path

BASE, PREVIA, GRUPO, PILOTO, FINAL = "aa40147a8", "248038363", "b4f5a3d97", "faf9b5f72", "875ebc599"
EQUIVALENTE = "f5375ecad"
SERIES = {
    "rotas": (BASE, PREVIA, GRUPO, PILOTO, FINAL),
    "sem_id": (BASE, PREVIA, GRUPO, PILOTO, FINAL),
    "controles": (GRUPO, FINAL),
}

VARIANTES = ("estendida", "cinema", "igual", "ingles", "hdr", "provedor", "outro_id", "outra_chave")


def chaves(serie):
    modos = ("addon", *VARIANTES) if serie == "controles" else (serie,)
    for modo in modos:
        restrita = modo in VARIANTES
        for altura, manual, politica, memoria in product(("2160", "1080"), "01", "01", "01"):
            for n in (1, 2, 3):
                for perm in permutations("ABC", n):
                    if restrita and (altura != "2160" or "B" not in perm or "C" not in perm):
                        continue
                    yield (modo, altura, "".join(perm), manual, politica, memoria)


def destino(rev, modo, altura, ordem, manual, politica, memoria):
    """Os eixos de recuperação e memória não alteram estas ofertas disponíveis."""
    automatico = manual == "0"
    if modo == "addon":
        valido = next((x for x in ordem if x != "A"), "-")
        return "-", valido if automatico else "-"
    if rev in (BASE, PREVIA) and "A" in ordem:
        if rev == BASE:
            return "A", "A"
        seguinte = "C" if "C" in ordem else "B" if "B" in ordem else "-"
        return "A", seguinte if automatico else "-"
    if "B" not in ordem:
        return "-", "C" if automatico and "C" in ordem else "-"
    if automatico and altura == "2160" and "C" in ordem:
        if rev == PILOTO and modo in ("rotas", "sem_id"):
            return "B", "C"
        if rev == FINAL and modo in ("rotas", "igual"):
            return "C", "C"
    return "B", "B"


def previsto(rev, chave):
    modo, origem, ordem, manual, politica, memoria = chave
    grupo, video = destino(rev, *chave)
    ep, altura = {"A": ("1", origem), "B": ("2", "1080"), "C": ("2", "2160"), "-": ("0", "0")}[video]
    prefixo = "ROTA" if modo == "rotas" else "EXTRA " + modo
    toca = video != "-"
    return " ".join((prefixo, *chave[1:], grupo, str(int(toca)), video, video, video, ep, altura, str(int(not toca))))


def resumo(linhas):
    entregas = Counter(l.split()[-4] for l in linhas)
    sondas = sum(int(l.split()[-7]) for l in linhas)
    texto = "".join(l + "\n" for l in sorted(linhas))
    return [str(len(linhas)), *(str(entregas[x]) for x in "ABC-"), str(sondas),
            hashlib.sha256(texto.encode("ascii")).hexdigest()]


def conferir(tabela):
    esperado = {(s, r) for s in SERIES for r in SERIES[s]}
    if set(tabela) != esperado:
        raise SystemExit("Conjunto inesperado de séries e revisões")
    for (s, r), valores in tabela.items():
        if resumo([previsto(r, c) for c in chaves(s)]) != valores:
            raise SystemExit(f"Contagens ou SHA256 de {s} {r} divergiram do contrato por cenário")


def verificar(serie, rev, arquivo, valores):
    dados = Path(arquivo).read_text(encoding="utf-8").splitlines()
    linhas = [l for l in dados if l.startswith(("ROTA ", "EXTRA "))]
    esperado = Counter(previsto(rev, c) for c in chaves(serie))
    real = Counter(linhas)
    if real != esperado:
        faltou = next(iter(esperado - real), "")
        sobrou = next(iter(real - esperado), "")
        raise SystemExit(f"{rev} {serie} divergente. Faltou [{faltou}] ou sobrou [{sobrou}]")
    if [l for l in dados if l.startswith("TOTAL ")] != ["TOTAL " + valores[0]] or resumo(linhas) != valores:
        raise SystemExit("Total ou SHA256 incorreto")
    print(serie, rev, len(linhas), "rotas reproduzidas")


def main():
    tabela = {}
    with Path(__file__).with_name("resumo.csv").open(encoding="utf-8", newline="") as arq:
        leitor = csv.reader(arq)
        if next(leitor) != "serie revisao casos e1 e2_1080p e2_2160p lista sondas sha256".split():
            raise SystemExit("Cabeçalho inesperado")
        for serie, rev, *valores in leitor:
            if (serie, rev) in tabela:
                raise SystemExit("Linha de resumo duplicada")
            tabela[serie, rev] = valores
    conferir(tabela)
    if len(sys.argv) == 1:
        print(len(tabela), "séries e", sum(int(v[0]) for v in tabela.values()), "rotas conferidas")
    elif len(sys.argv) == 4:
        serie, rev, saida = sys.argv[1:]
        ref = FINAL if rev == EQUIVALENTE else rev
        if (serie, ref) not in tabela:
            raise SystemExit("Série ou revisão desconhecida")
        verificar(serie, ref, saida, tabela[serie, ref])
        if rev != ref:
            print(rev, "equivalente a", ref)
    else:
        raise SystemExit("Use conferir.py [rotas|sem_id|controles revisao arquivo_de_saida]")


if __name__ == "__main__":
    main()
