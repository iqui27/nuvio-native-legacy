"""Valida a série e imprime medianas em ms, contagens GET e bytes no socket."""
import csv
from pathlib import Path
from statistics import median
import sys

from rodadas import CAMPOS, FASES, TIPOS


def resumir(path):
    with path.open(encoding="ascii", newline="") as arq:
        tabela = csv.DictReader(arq)
        assert tabela.fieldnames == CAMPOS
        linhas = [{k: v if k in ("tipo", "ordem", "lado", "sha256", "inicios_get") else int(v)
                   for k, v in linha.items()} for linha in tabela]
    n = len(linhas)
    assert n in (60, 120, 240)
    for k in ("cursor", "pos17", "indice_pos", "retorno_pos", "cab_bytes", "indice_bytes",
              "retorno_bytes", "pts_us", "tamanho", "sha256"):
        assert len({r[k] for r in linhas}) == 1, k
    for r in linhas:
        assert r["ordem"] == ("ABBA" if r["bloco"] % 2 == 1 else "BAAB")
        assert r["lado"] == r["ordem"][r["posicao"] - 1]
        assert r["indice_pos"] == 5_490_452_775 and r["indice_bytes"] == 2497
        assert r["cab_bytes"] >= r["cursor"] > 0
        assert 0 < r["retorno_pos"] < r["pos17"] < r["indice_pos"]
        assert r["retorno_gets"] == len(r["inicios_get"].split("_")) <= r["gets_fechamento"]
        assert r["retorno_fim_ns"] > 0
        tempos = []
        for fase in FASES:
            assert 0 < r[fase + "_resposta"] <= r[fase + "_pedido"]
            tempos.extend([r[fase + "_primeira_ns"], r[fase + "_fim_ns"]])
        assert tempos == sorted(tempos)
        assert sum(t < 0 for t in tempos) == {"abertura": 0, "lido": 1, "indice": 2,
                                              "retorno": 4, "frio": 0}[r["tipo"]]
    print("Ensaios", n, "amostra", linhas[0]["tamanho"], linhas[0]["sha256"])
    for fase in FASES:
        print(fase, *[sorted({r[fase + "_" + k] for r in linhas})
                      for k in ["pos", "pedido", "resposta", "leituras", "bytes"]])
    print("ms fase lado primeira_cab salto_indice salto_volta video gets bytes")
    for atraso in (0, 200, 650):
        for tipo in TIPOS:
            for lado in "AB":
                g = [r for r in linhas if (r["atraso_ms"], r["tipo"], r["lado"]) == (atraso, tipo, lado)]
                assert len(g) == n // 30
                assert len({(r["bloco"], r["posicao"]) for r in g}) == len(g)
                print(atraso, tipo, lado,
                      *(round(median(r[k] for r in g) / 1e6, 2) for k in
                        ["cab_primeira_ns", "cab_fim_ns", "indice_fim_ns", "retorno_fim_ns"]),
                      sorted({r["retorno_gets"] for r in g}), median(r["retorno_escritos"] for r in g))


if __name__ == "__main__":
    resumir(Path(sys.argv[1]))
