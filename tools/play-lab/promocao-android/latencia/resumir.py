"""Confere os pares da série cruzada e resume A menos B com medianas."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

ALVOS = {"continuo": 3_750_000, "salto": 2_505, "indice": 2_497}
CENARIOS = [(c, a, t) for c in ALVOS for a in (0, 200, 650) for t in ("adocao", "frio")]


def ler(caminho):
    grupos = defaultdict(dict)
    with caminho.open(encoding="ascii") as f:
        for raw in csv.DictReader(f):
            r = {k: (s if k in ("ordem", "lado", "caso", "tipo", "estado") else int(s))
                 for k, s in raw.items()}
            bloco, pos = r["bloco"], r["posicao"]
            assert bloco in range(1, 5) and pos in range(1, 5)
            assert r["ordem"] == ("ABBA" if bloco % 2 else "BAAB")
            assert r["ordem"][pos - 1] == r["lado"]
            if r["estado"] == "ok":
                assert ALVOS[r["caso"]] == r["entregues"]
                assert 0 < r["primeira_ns"] <= r["util_ns"]
                if r["caso"] == "continuo":
                    assert r["primeira_ns"] <= r["prefixo_ns"] <= r["util_ns"]
                else:
                    assert r["prefixo_ns"] == -1
                assert (r["antes_ns"] > 0) == (r["tipo"] == "adocao")
                assert 1 <= r["gets_primeira"] <= r["gets"] <= r["gets_fechamento"]
                assert r["enviados"] <= r["enviados_fechamento"]
            grupo = grupos[r["caso"], r["atraso_ms"], r["tipo"]]
            par = bloco, (pos - 1) // 2
            assert (par, r["lado"]) not in grupo
            grupo[par, r["lado"]] = r
    assert set(grupos) == set(CENARIOS)
    assert len({len(g) for g in grupos.values()}) == 1
    return grupos


def calcular(g):
    pares = sorted({p for p, lado in g})
    assert pares == [(b, p) for b in range(1, len(pares) // 2 + 1) for p in (0, 1)]
    bons = [(g[p, "A"], g[p, "B"]) for p in pares
            if g[p, "A"]["estado"] == g[p, "B"]["estado"] == "ok"]
    erros = [sum(g[p, lado]["estado"] != "ok" for p in pares) for lado in "AB"]
    saida = [len(bons), *erros]
    for campo in ("primeira_ns", "prefixo_ns", "util_ns", "gets_primeira", "gets", "enviados"):
        valores = [(a[campo], b[campo]) for a, b in bons if a[campo] >= 0 and b[campo] >= 0]
        if not valores:
            saida.extend([""] * 3)
            continue
        fator = 1e6 if campo.endswith("_ns") else 1
        a, b = zip(*valores)
        delta = [x - y for x, y in valores]
        saida.extend(round(median(xs) / fator, 3) for xs in (a, b, delta))
    delta = [(a["util_ns"] - b["util_ns"]) / 1e6 for a, b in bons]
    pos = [((a["util_ns"] - a["primeira_ns"]) - (b["util_ns"] - b["primeira_ns"])) / 1e6
           for a, b in bons]
    saida.extend([round(min(delta), 3), round(max(delta), 3), round(median(pos), 3)] if bons else [""] * 3)
    return saida


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    args = parser.parse_args()
    grupos = ler(args.csv)
    gravar = csv.writer(sys.stdout, lineterminator="\n")
    campos = ["primeira_ms", "prefixo_ms", "util_ms", "gets_primeira", "gets", "enviados"]
    gravar.writerow(["caso", "atraso_ms", "tipo", "pares_ok", "erros_A", "erros_B"] +
                    [f"{nome}_{rotulo}" for nome in campos for rotulo in ("A", "B", "A_menos_B")] +
                    ["min_delta_util_ms", "max_delta_util_ms", "delta_apos_primeira_ms"])
    for cenario in CENARIOS:
        gravar.writerow([*cenario, *calcular(grupos[cenario])])
