"""Verifica as 72 leituras limitadas, inclusive cada fronteira de ativação do pool."""
from collections import defaultdict
import csv
from pathlib import Path
import sys

M = 1 << 20
MIN = M // 8
TAMANHOS = (4096, M//4, M//4+1, M-1, M, M+1, 2*M, 2*M+1, 4*M, 4*M+1, 8*M, 8*M+1)


def previsto(mib, cauda, pos, n):
    pedaco = mib*M
    pedidos = [(pos, pos+min(M, n)-1)]
    if n > 2*pedaco:
        inicio = pos+M
    elif cauda and n > 2*MIN:
        parte = min(M, max(MIN, (n+3)//4))
        inicio = pos+parte
        pedaco = min(pedaco, max(MIN, (n-parte+2)//3))
    else:
        if n > M:
            pedidos.append((pos, pos+n-1))
        return pedidos, 0
    extras = [(i, min(i+pedaco, pos+n)-1) for i in range(inicio, pos+n, pedaco)]
    return pedidos+extras, len(extras)


def conferir(caminho):
    with caminho.open("r", encoding="ascii", newline="") as arquivo:
        linhas = list(csv.DictReader(arquivo))
    vistos = set()
    hashes = defaultdict(set)
    for r in linhas:
        mib, n, pos, total = (int(r[k]) for k in ("mib", "tamanho", "pos", "total"))
        cauda = r["caso"] == "cauda"
        assert r["caso"] in ("cauda", "miolo")
        assert pos == (total-n if cauda else 1_600_019)
        assert pos + n <= total
        vistos.add((mib, n, cauda))
        assert len(r["sha256"]) == 64 and int(r["sha256"], 16) >= 0
        hashes[n, cauda].add(r["sha256"])
        faixas = [tuple(map(int, f.split("-"))) for f in r["faixas"].split("_")]
        pedidos, contatos = previsto(mib, cauda, pos, n)
        assert int(r["gets"]) == len(faixas) == len(pedidos)
        assert int(r["contatos"]) == contatos
        assert faixas[0][:2] == pedidos[0]
        assert sorted(f[:2] for f in faixas) == pedidos, (mib, n, cauda, faixas, pedidos)
        assert all(pos <= a <= b < pos + n and 0 <= c <= b-a+1 for a, b, c in faixas)
        assert int(r["escritos"]) == sum(c for a, b, c in faixas)
        assert 0 < int(r["pico"]) <= 4 and int(r["vagas"]) == 4 and int(r["bytes_eventos"]) == n
    assert vistos == {(m, n, c) for m in (1, 2, 4) for n in TAMANHOS for c in (False, True)}
    assert len(vistos) == len(linhas) and all(len(h) == 1 for h in hashes.values())
    print(len(linhas), "janelas, comprimentos exatos, hashes iguais, 4 vagas livres")
    return linhas


if __name__ == "__main__":
    conferir(Path(sys.argv[1]))
