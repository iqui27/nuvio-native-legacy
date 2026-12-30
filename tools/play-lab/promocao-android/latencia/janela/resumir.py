"""Audita a grade fixa e calcula tempos pareados B menos J."""
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median
import sys

from rodar import cenarios


def ler(caminho):
    grupos = defaultdict(dict)
    with caminho.open(encoding="ascii") as f:
        for linha in csv.DictReader(f):
            r = {k: (s if k in ("ordem", "lado", "caso", "tipo", "condicao", "estado") else int(s))
                 for k, s in linha.items()}
            b, p = r["bloco"], r["posicao"]
            assert b in (1, 2) and p in range(1, 5)
            assert r["ordem"] == ("BJJB" if b == 1 else "JBBJ")
            assert r["lado"] == r["ordem"][p - 1]
            assert r["ativos_final"] == 0
            assert r["enviados"] <= r["enviados_fechamento"]
            if r["estado"] == "ok":
                assert 0 < r["primeira_ns"] <= r["util_ns"]
                assert r["entregues"] == {
                    "continuo": 10 * 1024 * 1024, "cabecalho": 65_536 + 2497, "salto": 8 + 2497,
                    "indice": 2497, "cancelar": 160 * 1024, "controle": 3_750_000
                }[r["caso"]]
                if r["caso"] in ("continuo", "controle"):
                    assert r["primeira_ns"] <= r["prefixo_ns"] <= r["bloco_ns"] <= r["util_ns"]
                    assert 0 < r["gets_bloco"] <= r["gets"]
                    assert r["bytes_bloco"] <= r["enviados"]
                assert r["gets_primeira"] <= r["gets"] <= r["gets_fechamento"]
            chave = tuple(r[k] for k in ("caso", "atraso_ms", "tipo", "serial_kib_s", "range_kib_s", "condicao"))
            par = b, (p - 1) // 2, r["lado"]
            assert par not in grupos[chave]
            grupos[chave][par] = r
    assert set(grupos) == set(cenarios()) and all(len(g) == 8 for g in grupos.values())
    return grupos


def calcular(grupo):
    pares = [(grupo[b, p, "B"], grupo[b, p, "J"]) for b in (1, 2) for p in (0, 1)]
    bons = [(a, b) for a, b in pares if a["estado"] == b["estado"] == "ok"]
    registro = [len(bons), *(sum(par[i]["estado"] != "ok" for par in pares) for i in (0, 1))]
    for medida in CAMPOS:
        fator = 1e6 if medida.endswith("_ns") else 1
        pontos = [(a[medida], b[medida]) for a, b in bons if min(a[medida], b[medida]) >= 0]
        if pontos:
            deltas = [a - b for a, b in pontos]
            x, y = zip(*pontos)
            registro += [round(median(v) / fator, 3) for v in (x, y, deltas)]
        else:
            registro += [""] * 3
    for medida in ("bloco_ns", "util_ns"):
        deltas = [(x[medida] - y[medida]) / 1e6 for x, y in bons if min(x[medida], y[medida]) >= 0]
        registro.extend([round(min(deltas), 3), round(max(deltas), 3)] if deltas else ["", ""])
    return registro


CAMPOS = ("primeira_ns", "prefixo_ns", "bloco_ns", "util_ns", "gets_bloco", "bytes_bloco", "gets", "enviados")
if __name__ == "__main__":
    grupos = ler(Path(sys.argv[1]))
    saida = csv.writer(sys.stdout, lineterminator="\n")
    saida.writerow(["caso", "atraso_ms", "tipo", "serial_kib_s", "range_kib_s", "condicao",
                    "pares_ok", "rejeicoes_B", "rejeicoes_J"] +
                   [k.replace("_ns", "_ms") + "_" + v for k in CAMPOS for v in ("B", "J", "B_menos_J")] +
                   ["delta_bloco_min_ms", "delta_bloco_max_ms", "delta_final_min_ms", "delta_final_max_ms"])
    for c in cenarios():
        saida.writerow([*c, *calcular(grupos[c])])
