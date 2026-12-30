"""Confere todos os campos dos testes de admissão, inclusive recuos e custos."""
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys
from serie_criterio import CAMPOS, FILTRO

QUADROS = [(0, 1), (0, 8), (0, 24)]
BUSCAS = [(17_250_000, 1), (24_250_000, 1), (47_250_000, 1)]


def conferir(caminho):
    with caminho.open(encoding="ascii", newline="") as entrada:
        tabela = csv.DictReader(entrada)
        assert tabela.fieldnames == CAMPOS
        texto = {"lado", "ordem", "layout", "perfil", "estado", "saltos", "sha256", "sequencia", "faixas"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in tabela]
    sessoes = defaultdict(list)
    for r in linhas:
        chave = r["layout"], r["atraso_ms"], r["perfil"], r["bloco"], r["posicao"]
        sessoes[chave].append(r)
    casos = FILTRO
    ordens = ["NVVN"]
    assert set(sessoes) == {(*c, b, p) for c in casos for b in range(1, len(ordens) + 1) for p in range(1, 5)}
    for (layout, atraso, perfil, bloco, pos), grupo in sessoes.items():
        ordem = ordens[bloco - 1]
        lado = ordem[pos - 1]
        inicio = grupo[0]
        assert inicio["esperados"] == ((1 << 20) - inicio["cursor"] if lado == "V" else 0)
        assert inicio["copiados"] == 0
        adotar = lado == "V" and inicio["disponiveis"] >= inicio["esperados"]
        assert inicio["guardou"] == int(lado == "V") and inicio["reutilizou"] == int(adotar)
        assert inicio["saltos"] == f'{inicio["cues"]}_{inicio["cursor"]}'
        if lado == "V":
            assert inicio["janela_ns"] > 0 and inicio["consulta_ns"] >= 0
        esperadas = QUADROS + (BUSCAS if perfil == "normal" else [])
        assert [(r["alvo_us"], r["amostra"]) for r in grupo] == esperadas
        for r in grupo:
            assert r["ordem"] == ordem and r["lado"] == lado and r["estado"] == "ok"
            assert r["inicios"] == r["encerramentos"]
            assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 <= r["pico_visto"] <= 4
            assert 0 < r["gets"] <= r["gets_fim"] and r["escritos"] <= r["escritos_fim"]
            faixas = [tuple(map(int, x.split("-"))) for x in r["faixas"].split("_")]
            assert r["gets"] == len(faixas) and faixas[0][0] == r["destino"]
            assert all(0 <= a <= z < r["total"] for a, z in faixas)
            if r["alvo_us"] == 0:
                assert faixas[1] == (r["cues"], r["total"] - 1)
                assert r["ativos_get_indice"] == r["ativos_abertura_indice"] == (2 if lado == "V" else 1)
                if r["amostra"] == 1:
                    assert r["gets"] == (2 if adotar else 3)
                if not adotar:
                    assert faixas[2][0] == r["cursor"]
            else:
                assert r["guardou"] == r["reutilizou"] == 0 and r["saltos"] == "-"
                assert r["mapa_us"] == r["pts_us"] <= r["alvo_us"]
            assert 0 < r["primeira_ns"] <= r["amostra_ns"]
            for campo in ("sha256", "sequencia"):
                assert len(r[campo]) == 64 and int(r[campo], 16) >= 0
    for alvo, ordem in QUADROS + BUSCAS:
        g = [r for r in linhas if (r["alvo_us"], r["amostra"]) == (alvo, ordem)]
        for k in ("pts_us", "tamanho", "sha256", "sequencia", "bytes"):
            assert len({r[k] for r in g}) == 1, (alvo, ordem, k)
    print(len(sessoes), "sessões", len(linhas), "linhas")
    for layout, atraso, perfil in casos:
        for lado in "NV":
            grupo = [r for r in linhas if (r["layout"], r["atraso_ms"], r["perfil"],
                     r["lado"], r["alvo_us"]) == (layout, atraso, perfil, lado, 0)]
            primeiras = [r for r in grupo if r["amostra"] == 1]
            print(atraso, perfil, lado, "usos", sum(r["reutilizou"] for r in primeiras),
                  "disponíveis", [r["disponiveis"] for r in primeiras],
                  "tempos", *(round(median(r["amostra_ns"] for r in grupo if r["amostra"] == n)/1e6, 2)
                              for n in (1, 8, 24)))
    return linhas


if __name__ == "__main__":
    conferir(Path(sys.argv[1]))
