#!/usr/bin/env python3
"""Resumo pareado de tests/fusao_custo.sh. O CSV de saída não decide a ativação."""

import argparse
import csv
import math
import sys
from collections import defaultdict
from itertools import product
from pathlib import Path
from statistics import median

VIAS = ("geral", "opaca", "tabela")
MEDIDAS = (
    "envio_ms",
    "parede_ms",
    "cpu_ms",
    "envio_p95_ms",
    "envio_p99_ms",
    "lote_mediana_ms",
    "lote_max_ms",
    "rss_amostrado_bytes",
    "rss_max_processo_bytes",
)
INICIO = [
    "bloco",
    "ordem",
    "pos",
    "programa",
    "cena",
    "via",
    "muda",
    "desenho",
    "lotes",
    "quadros_lote",
    "telas",
]


def exigir(ok, mensagem):
    if not ok:
        raise ValueError(mensagem)


def ler(caminho):
    registros = defaultdict(list)
    with caminho.open(encoding="utf-8", newline="") as arq:
        csv_in = csv.reader(arq, strict=True)
        exigir(next(csv_in, []) == INICIO + list(MEDIDAS), "Cabeçalho incompatível")
        primeira = None
        for bloco, pos, cena, fusao in product(
            range(1, 6), range(1, 5), range(1, 7), (False, True)
        ):
            linha = next(csv_in, [])
            exigir(
                len(linha) == len(INICIO) + len(MEDIDAS),
                f"Linha {csv_in.line_num} incompleta",
            )
            if primeira is None:
                primeira = linha[1]
                exigir(primeira in ("ABBA", "BAAB"), "Ordem inicial inválida")
            ordem = (
                primeira if bloco % 2 else primeira.translate(str.maketrans("AB", "BA"))
            )
            programa = ordem[pos - 1]
            teste = (cena + bloco - 2) % 6
            via, muda = VIAS[teste // 2], teste % 2
            desenho = (
                ("atual" if programa == "A" else "seletiva") if fusao else "separada"
            )
            esperado = [
                bloco,
                ordem,
                pos,
                programa,
                cena,
                via,
                muda,
                desenho,
                8,
                24,
                2 if fusao else 3,
            ]
            exigir(
                linha[: len(INICIO)] == list(map(str, esperado)),
                f"Ordem ou cenário inválido na linha {csv_in.line_num}",
            )
            valores = dict(zip(MEDIDAS, map(float, linha[len(INICIO) :])))
            exigir(
                all(math.isfinite(v) and v > 0 for v in valores.values()),
                "Medida inválida",
            )
            exigir(
                valores["parede_ms"] >= valores["envio_ms"]
                and valores["envio_p99_ms"] >= valores["envio_p95_ms"]
                and valores["lote_max_ms"] >= valores["lote_mediana_ms"],
                "Tempos inconsistentes",
            )
            for k, v in valores.items():
                registros[bloco, via, muda, k, programa, fusao].append(v)
        exigir(next(csv_in, None) is None, "Linhas excedentes")
    return primeira, registros


def resumir(rodadas):
    # Cada processo contribui uma vez por cenário. Nunca agrupar os 192
    # envios como 192 execuções independentes, nem calcular p99 de médias.
    for via, muda, k in product(VIAS, (0, 1), MEDIDAS):
        blocos = []
        for _, dados in rodadas:
            for bloco in range(1, 6):
                a, b, ca, cb = (
                    median(dados[bloco, via, muda, k, p, f])
                    for f in (True, False)
                    for p in "AB"
                )
                blocos.append(
                    (a, b, 100 * (b / a - 1), 100 * (cb / ca - 1), 100 * (b / cb - 1))
                )
        a, b, efeito, controle, contra_separada = zip(*blocos)
        yield [
            via,
            muda,
            k,
            len(blocos),
            median(a),
            median(b),
            round(median(efeito), 3),
            round(median(controle), 3),
            round(median(contra_separada), 3),
            sum(d > 0 for d in efeito),
        ]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument(
        "csv", type=Path, nargs="+", help="Uma rodada ou duas rodadas de ordens opostas"
    )
    args = p.parse_args()
    try:
        exigir(len(args.csv) <= 2, "Use um par por configuração de laboratório")
        rodadas = [ler(f) for f in args.csv]
        if len(rodadas) == 2:
            exigir(
                rodadas[0][0] != rodadas[1][0], "Repita a segunda rodada com --inverter"
            )
        saida = csv.writer(sys.stdout, lineterminator="\n")
        saida.writerow(
            [
                "via",
                "muda",
                "medida",
                "blocos",
                "mediana_A",
                "mediana_B",
                "B_vs_A_pct",
                "controle_B_vs_A_pct",
                "B_vs_separada_pct",
                "blocos_B_maior",
            ]
        )
        saida.writerows(resumir(rodadas))
    except (OSError, ValueError, csv.Error) as erro:
        p.error(str(erro))


if __name__ == "__main__":
    main()
