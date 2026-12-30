"""Valida a assinatura observada com o DataSpec original do Media3 em A, B e M."""
from collections import Counter
import csv
from pathlib import Path
from statistics import median
import sys


def conferir(path):
    with path.open(encoding="ascii", newline="") as f:
        linhas = list(csv.DictReader(f))
    assert len(linhas) == 48
    assert Counter(r["lado"] for r in linhas) == {"A": 16, "B": 16, "M": 16}
    assert len({r["sha256"] for r in linhas if r["estado"] == "ok"}) == 1
    for r in linhas:
        assert r["eventos_abertos"] == "0"
        if r["perfil"] == "eco":
            assert r["tipo"] == "indice" and r["excedentes"] == "1"
            assert r["estado"] == "IOException" and r["sha256"] == "semamostra"
            continue
        assert r["estado"] == "ok"
        pos = list(map(int, r["inicios_get"].split("_")))
        normal = [0, int(r["indice_pos"]), int(r["retorno_pos"])]
        if r["tipo"] == "abertura":
            normal.insert(1, 0)
            assert r["serial_bytes"] == "0"
        elif r["tipo"] == "lido":
            normal.insert(1, int(r["cab_resposta"]))
        elif r["tipo"] == "indice":
            normal.insert(1, normal[1])
        elif r["tipo"] == "retorno":
            normal.append(normal[2])
        assert pos == normal
    print("Estados", Counter((r["lado"], r["estado"]) for r in linhas))
    for atraso in ("0", "200", "650"):
        for l in "ABM":
            g = [r for r in linhas if (r["atraso_ms"], r["tipo"], r["lado"]) == (atraso, "abertura", l)]
            assert len(g) == 2
            print(atraso, l, *(round(median(int(r[k]) for r in g)/1e6, 2)
                  for k in ("cab_primeira_ns", "retorno_fim_ns")),
                  g[0]["inicios_get"], g[0]["serial_bytes"])


if __name__ == "__main__":
    conferir(Path(sys.argv[1]))
