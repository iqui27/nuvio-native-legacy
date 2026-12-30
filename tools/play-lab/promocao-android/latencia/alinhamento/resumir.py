"""Confere medidas brutas e produz medianas por cenário sem descartar controles."""
from collections import defaultdict
import csv
import statistics
import sys

PARAMS = ("caso", "atraso_ms", "tipo", "serial_kib_s", "range_kib_s", "condicao")
MEDIDAS = ("primeira_ns", "prefixo_ns", "bloco_ns", "dez_ns", "util_ns", "gets_bloco", "bytes_bloco",
           "gets_dez", "bytes_dez", "gets", "enviados")
ALVO = {"continuo": 13_107_200, "salto": 2505, "cabecalho": 65536 + 2497,
        "cancelar": 160 * 1024, "indice": 2497, "controle": 3_750_000}


def cenarios(f):
    grupos = defaultdict(dict)
    for linha in csv.DictReader(f):
        r = {k: (s if k in ("lado", "ordem", "caso", "tipo", "estado", "condicao") else int(s))
             for k, s in linha.items()}
        b, p = r["bloco"], r["posicao"]
        assert b in (1, 2) and 1 <= p <= 4
        assert r["ordem"] == ("BKKB", "KBBK")[b-1] and r["ordem"][p-1] == r["lado"]
        assert r["ativos_final"] == 0 and r["enviados"] <= r["enviados_fechamento"]
        if r["estado"] == "ok":
            assert r["entregues"] == ALVO[r["caso"]]
            assert 0 < r["primeira_ns"] <= r["util_ns"]
            assert 1 <= r["gets_primeira"] <= r["gets"] <= r["gets_fechamento"]
            if r["caso"] == "continuo":
                assert r["primeira_ns"] <= r["prefixo_ns"] <= r["bloco_ns"] <= r["dez_ns"] <= r["util_ns"]
                assert r["bytes_bloco"] <= r["bytes_dez"] <= r["enviados"]
                assert r["gets_bloco"] <= r["gets_dez"] <= r["gets"]
        grupo = grupos[tuple(r[k] for k in PARAMS)]
        indice = b, (p - 1) // 2, r["lado"]
        assert indice not in grupo
        grupo[indice] = r
    assert len(grupos) == 20 and all(len(g) == 8 for g in grupos.values())
    return grupos


def resumo(g):
    pares = [(g[b, p, "B"], g[b, p, "K"]) for b in (1, 2) for p in (0, 1)]
    bons = [(b, k) for b, k in pares if b["estado"] == k["estado"] == "ok"]
    valores = [len(bons), *(sum(par[i]["estado"] != "ok" for par in pares) for i in (0, 1))]
    for nome in MEDIDAS:
        escala = 1e6 if nome.endswith("_ns") else 1
        pontos = [(b[nome], k[nome]) for b, k in bons if min(b[nome], k[nome]) >= 0]
        if not pontos:
            valores += [""] * 3
            continue
        x, y = zip(*pontos)
        dif = [b - k for b, k in pontos]
        valores += [round(statistics.median(v) / escala, 3) for v in (x, y, dif)]
    for nome in ("bloco_ns", "dez_ns", "util_ns"):
        dif = [(b[nome] - k[nome]) / 1e6 for b, k in bons if min(b[nome], k[nome]) >= 0]
        valores += [round(min(dif), 3), round(max(dif), 3)] if dif else ["", ""]
    return valores


if __name__ == "__main__":
    with open(sys.argv[1], encoding="ascii") as arquivo:
        grupos = cenarios(arquivo)
    saida = csv.writer(sys.stdout, lineterminator="\n")
    saida.writerow([*PARAMS, "pares_ok", "rejeicoes_B", "rejeicoes_K"] +
                   [f"{n.replace('_ns', '_ms')}_{v}" for n in MEDIDAS for v in ("B", "K", "B_menos_K")] +
                   [f"{n}_{v}_ms" for n in ("delta_bloco", "delta_dez", "delta_final") for v in ("min", "max")])
    for cenario, grupo in grupos.items():
        saida.writerow([*cenario, *resumo(grupo)])
