#!/usr/bin/env python3
"""Confere os casos registrados sem recompilar e sem rede."""

import csv
from hashlib import sha256
from itertools import permutations, product
from pathlib import Path

REVISOES = ("aa40147a8", "248038363", "909d5dbda")
SERIES = {
    ("aa40147a8", "0", "aa40147a8"),
    ("248038363", "0", "248038363"),
    ("909d5dbda", "0", "909d5dbda"),
    ("53c159803", "0", "909d5dbda"),
    ("f919974d9", "0", "909d5dbda"),
    ("f919974d9", "1", "909d5dbda"),
}


def combinacoes():
    for manual, salva in product("01", repeat=2):
        for politica in "01":
            for prioridade in "03":
                for n in range(1, 4):
                    for ordem in permutations("123", n):
                        yield "proximo", manual, salva, "".join(ordem), politica, prioridade
            for c in ("continuar", "retomar", "tardio"):
                yield c, manual, salva, "132", politica, "0"
        for c in ("perfil", "sessao", "fim"):
            yield c, manual, salva, "2", "0", "0"


def confere(r):
    c, manual, ordem, prioridade = r["cenario"], r["manual"], r["ordem"], r["prioridade"]
    cancelado = c in ("perfil", "sessao", "fim")
    tocar = not cancelado and "2" in ordem and (
        manual == "0" or (c == "proximo" and prioridade != "3")
    )
    destino = "2" if tocar else "0"
    usa_grupo = c == "proximo" and prioridade != "3"
    return (
        r["consultas_grupo"] == str(int(usa_grupo))
        and r["perfil"] == ("2" if c == "perfil" else "1")
        and (r["temporada"], r["episodio"]) == (("0", "0") if cancelado else ("1", "2"))
        and (r["buscas_player"] == "0" if cancelado else
             int(r["buscas_player"]) + int(r["buscas_ficha"]) > 0)
        and r["grupo"] == ("2" if usa_grupo and "2" in ordem else "0")
        and r["sondas"] == str(int(tocar))
        and r["primeira"] == r["ultima"] == r["video"] == destino
        and r["folha"] == str(int(not cancelado and not tocar))
    )


def main():
    esperadas = set(combinacoes())
    with Path(__file__).with_name("casos.csv").open(encoding="utf-8", newline="") as arq:
        tabela = list(csv.DictReader(arq))
    if len(tabela) != len(REVISOES) * len(esperadas):
        raise SystemExit("Quantidade de linhas inesperada")
    with Path(__file__).with_name("resumo.csv").open(encoding="utf-8", newline="") as arq:
        resumo = list(csv.DictReader(arq))
    series = {(r["revisao"], r["lg"], r["dados"]) for r in resumo}
    if len(resumo) != len(SERIES) or series != SERIES or {r["dados"] for r in resumo} != set(REVISOES):
        raise SystemExit("Séries ausentes, repetidas ou inesperadas no resumo")
    for rev in REVISOES:
        linhas = [r for r in tabela if r["revisao"] == rev]
        chaves = {tuple(r[k] for k in ("cenario", "manual", "guardada", "ordem",
                                       "politica", "prioridade")) for r in linhas}
        if len(linhas) != len(esperadas) or chaves != esperadas:
            raise SystemExit(f"{rev} tem casos ausentes ou repetidos")
        for r in linhas:
            if r["resultado"] != ("ok" if confere(r) else "falha"):
                raise SystemExit(f"Divergência entre dados e resultado em {r}")
        falhas = sum(r["resultado"] == "falha" for r in linhas)
        vizinhos = sum(r["video"] in ("1", "3") for r in linhas)
        entregues = sum(r["video"] == "2" for r in linhas)
        listas = sum(r["folha"] == "1" for r in linhas)
        print(f"{rev}  casos={len(linhas)}  falhas={falhas}  E2={entregues}  "
              f"vizinhos={vizinhos}  listas={listas}")
        normalizadas = "".join("PROX " + " ".join(list(r.values())[1:-1]) + "\n" for r in linhas)
        assinatura = sha256(normalizadas.encode("ascii")).hexdigest()
        for serie in resumo:
            if serie["dados"] != rev:
                continue
            inativos = sum(r["video"] == r["folha"] == "0" for r in linhas)
            erros_grupo = sum(r["grupo"] in ("1", "3") for r in linhas)
            totais = [len(linhas), falhas, entregues, vizinhos, listas, inativos, erros_grupo]
            colunas = ("casos", "falhas", "e2", "vizinhos", "listas", "sem_acao", "grupos_errados")
            if totais != [int(serie[k]) for k in colunas] or assinatura != serie["sha256"]:
                raise SystemExit(f"Resumo divergente para {serie['revisao']}")
        if rev == REVISOES[-1] and falhas:
            raise SystemExit("O candidato contém falhas")


if __name__ == "__main__":
    main()
