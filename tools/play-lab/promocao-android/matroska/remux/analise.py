"""Valida as quatro amostras de cada execução e resume as medianas."""
from collections import Counter
import csv
from pathlib import Path
from statistics import median
import sys

from serie import CAMPOS, CASOS

ALVOS = [0, 17_250_000, 24_250_000, 47_250_000]


def analisar(caminho):
    with caminho.open(encoding="ascii", newline="") as f:
        tabela = csv.DictReader(f)
        assert tabela.fieldnames == CAMPOS
        texto = {"tipo", "ordem", "lado", "sha256", "posicoes", "consumos", "faixas"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in tabela]
    chave = lambda r: (r["atraso_ms"], r["tipo"], r["lado"], r["alvo_us"])
    assert Counter(map(chave, linhas)) == Counter({
        (a, t, l, u): 4 for a, t in CASOS for l in "TF" for u in ALVOS})
    assert len({(chave(r), r["bloco"], r["posicao"]) for r in linhas}) == len(linhas)
    for r in linhas:
        assert r["ordem"] == ("TFFT", "FTTF")[r["bloco"]-1]
        assert r["lado"] == r["ordem"][r["posicao"]-1]
        assert (r["cues"] < r["cluster"]) == (r["lado"] == "F")
        assert 0 < r["primeira_ns"] <= r["amostra_ns"]
        assert r["gets"] == len(r["faixas"].split("_")) <= r["gets_fechamento"]
        assert 0 < r["escritos"] <= r["escritos_fechamento"]
        faixas = [tuple(map(int, x.split("-"))) for x in r["faixas"].split("_")]
        assert all(0 <= i <= j < r["total"] for i, j in faixas)
        assert faixas[0][0] == r["destino"]
        saltos = [] if r["posicoes"] == "-" else list(map(int, r["posicoes"].split("_")))
        assert len(saltos) == r["saltos"]
        if r["alvo_us"]:
            assert r["mapa_us"] == r["pts_us"] <= r["alvo_us"]
            assert r["destino"] >= r["cluster"]
            assert not saltos
        else:
            assert r["destino"] == 0
            assert len(saltos) == (2 if r["lado"] == "T" else 0)
            if saltos:
                assert saltos[0] == r["cues"] and saltos[1] >= r["cluster"]
        if saltos:
            assert all(any(pos == i for i, _ in faixas) for pos in saltos)
    for alvo in ALVOS:
        grupo = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("pts_us", "tamanho", "sha256", "bytes"):
            assert len({r[k] for r in grupo}) == 1, k
        print("Alvo", alvo, "PTS", grupo[0]["pts_us"], "bytes", grupo[0]["tamanho"], grupo[0]["sha256"])
    print("ms tipo lado alvo_s primeira_ms amostra_ms bytes gets escritos saltos")
    for a, t in CASOS:
        for u in ALVOS:
            for l in "TF":
                g = [r for r in linhas if chave(r) == (a, t, l, u)]
                print(a, t, l, u/1e6, *(round(median(r[k] for r in g)/1e6, 2)
                    for k in ("primeira_ns", "amostra_ns")),
                    *(median(r[k] for r in g) for k in ("bytes", "gets", "escritos", "saltos")))


if __name__ == "__main__":
    analisar(Path(sys.argv[1]))
