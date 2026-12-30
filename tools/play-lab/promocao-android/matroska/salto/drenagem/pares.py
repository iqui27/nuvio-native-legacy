"""Pareamento posterior da captura D, sem reexecutar nem filtrar a medição."""
from collections import defaultdict
from contextlib import redirect_stdout
import csv
from io import StringIO
from pathlib import Path
from statistics import median
import sys

from analise_drenagem import conferir


def parear(linhas):
    pares = defaultdict(lambda: {"N": {}, "D": {}})
    for r in linhas:
        if r["alvo_us"]:
            continue
        chave = r["layout"], r["atraso_ms"], r["perfil"], r["bloco"], (r["posicao"] + 1) // 2
        pares[chave][r["lado"]][r["amostra"]] = r
    assert len(pares) == 64
    saida = []
    for (layout, atraso, perfil, bloco, par), lados in pares.items():
        n, d = lados["N"], lados["D"]
        n1, d1 = (t.get(1, t.get(0)) for t in (n, d))
        assert n1["estado"] == d1["estado"]
        assert abs(n1["posicao"] - d1["posicao"]) == 1
        grupo = (d1["estado"] if d1["estado"] != "ok" else "frontal" if layout == "frente"
                 else "adotada" if d1["reutilizou"] else "reaberta")
        item = dict(layout=layout, atraso_ms=atraso, perfil=perfil, bloco=bloco, par=par,
                    ordem="ND" if n1["posicao"] < d1["posicao"] else "DN", grupo=grupo,
                    primeira_d_ns=d1["primeira_ns"], copiados=d1["copiados"],
                    descartados=0 if grupo == "adotada" else d1["copiados"])
        for i in (1, 8, 24):
            if i in n:
                item[f"ganho_{i}_ns"] = n[i]["amostra_ns"] - d[i]["amostra_ns"]
                item[f"delta_gets_{i}"] = d[i]["gets"] - n[i]["gets"]
                item[f"delta_bytes_{i}"] = d[i]["escritos"] - n[i]["escritos"]
            else:
                assert i not in d
                item[f"ganho_{i}_ns"] = item[f"delta_gets_{i}"] = item[f"delta_bytes_{i}"] = ""
        item["delta_gets_fim"] = d1["gets_fim"] - n1["gets_fim"]
        item["delta_bytes_fim"] = d1["escritos_fim"] - n1["escritos_fim"]
        saida.append(item)
    return saida


def relatorio(pares):
    print("ganho ms N-D, GETs e bytes D-N por par, medianas de 1/8/24 e fechamento")
    for grupo in dict.fromkeys(r["grupo"] for r in pares):
        g = [r for r in pares if r["grupo"] == grupo]
        for chave in [None, *dict.fromkeys((r["atraso_ms"], r["perfil"]) for r in g)]:
            itens = [r for r in g if chave is None or (r["atraso_ms"], r["perfil"]) == chave]
            def med(k):
                return median(r[k] for r in itens)
            marcadores = (1, 8, 24, "fim") if itens[0]["ganho_1_ns"] != "" else ("fim",)
            print(grupo, chave or "todos", len(itens),
                  [round(med(f"ganho_{i}_ns") / 1e6, 2) for i in marcadores if i != "fim"],
                  [med(f"delta_gets_{i}") for i in marcadores], [med(f"delta_bytes_{i}") for i in marcadores],
                  "descartados", med("descartados"))
    for atraso in (0, 50, 200, 650):
        g = [r for r in pares if r["layout"] == "final" and r["atraso_ms"] == atraso]
        print(atraso, "ms, limites D até a primeira leitura",
              *(f(r["primeira_d_ns"] for r in g) for f in (min, max)))
    for grupo in ("adotada", "reaberta"):
        g = [r for r in pares if r["grupo"] == grupo and r["primeira_d_ns"] < 100_000_000]
        print("filtro retrospectivo <100 ms", grupo, len(g), sum(r["descartados"] for r in g))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("Uso: pares.py drenagem.csv [CSV_NOVO]")
    with redirect_stdout(StringIO()):
        linhas = conferir(Path(sys.argv[1]))
    pares = parear(linhas)
    if len(sys.argv) == 3:
        with Path(sys.argv[2]).open("x", newline="", encoding="ascii") as arq:
            gravar = csv.DictWriter(arq, fieldnames=tuple(pares[0]), lineterminator="\n")
            gravar.writeheader()
            gravar.writerows(pares)
    relatorio(pares)
