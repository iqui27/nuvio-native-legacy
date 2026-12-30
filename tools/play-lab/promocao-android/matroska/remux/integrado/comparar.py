"""Compara os resultados de B e da integração sem presumir soma dos ganhos."""
import csv
from pathlib import Path
from statistics import median
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from analise import ALVOS, analisar
from serie import CASOS


def abrir(path):
    with path.open(encoding="ascii", newline="") as f:
        return list(csv.DictReader(f))


def comparar(b, m):
    for caminho in (b, m):
        analisar(caminho)
    base, novo = abrir(b), abrir(m)
    conferir = ("bloco", "ordem", "posicao", "lado", "atraso_ms", "tipo", "total", "cues",
                "cluster", "alvo_us", "destino", "mapa_us", "bytes", "pts_us", "tamanho",
                "sha256", "saltos", "posicoes", "consumos")
    for antes, depois in zip(base, novo):
        assert all(antes[k] == depois[k] for k in conferir), "mídia ou salto divergente"
        faixa = lambda r: [int(x.split("-")[0]) for x in r["faixas"].split("_")]
        if antes["tipo"] == "abertura" and antes["alvo_us"] == "0":
            assert faixa(antes)[:2] == [0, 0]
            if depois["lado"] == "T":
                assert faixa(depois) == [0] + list(map(int, depois["posicoes"].split("_")))
            else:
                assert len(faixa(depois)) == 2 and 0 < faixa(depois)[1] <= 4096
        else:
            assert sorted(faixa(antes)) == sorted(faixa(depois))
    print("atraso tipo layout alvo_s amostra_B_ms amostra_M_ms GET_B GET_M socket_B socket_M")
    for atraso, tipo in CASOS:
        for alvo in ALVOS:
            for lado in "TF":
                def mediana(dados, nome):
                    return median(int(r[nome]) for r in dados if
                                  (int(r["atraso_ms"]), r["tipo"], r["lado"], int(r["alvo_us"]))
                                  == (atraso, tipo, lado, alvo))
                print(atraso, tipo, lado, alvo/1e6,
                      *(round(mediana(d, "amostra_ns")/1e6, 2) for d in (base, novo)),
                      *(mediana(d, k) for k in ("gets", "escritos") for d in (base, novo)))


if __name__ == "__main__":
    comparar(*(Path(a) for a in sys.argv[1:]))
