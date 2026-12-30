"""Valida o arquivo cru. Contagens incluem os GETs especulativos já vistos na origem."""
from collections import Counter, defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from serie import CAMPOS, CASOS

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
    assert set(sessoes) == {(*c, b, p) for c in CASOS for b in (1, 2) for p in range(1, 5)}
    for (layout, atraso, perfil, bloco, pos), grupo in sessoes.items():
        ordem = ("NSSN", "SNNS")[bloco - 1]
        lado = ordem[pos - 1]
        falha = {"cancelar": "cancelado", "invalido": "faixa_invalida"}.get(perfil)
        if perfil == "truncado" and lado == "S":
            falha = "leitura_curta"
        esperadas = [(0, 0)] if falha else QUADROS + (BUSCAS if perfil == "normal" else [])
        assert [(r["alvo_us"], r["amostra"]) for r in grupo] == esperadas
        for r in grupo:
            assert r["ordem"] == ordem and r["lado"] == lado
            assert r["estado"] == (falha or "ok")
            assert r["inicios"] == r["encerramentos"]
            assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 <= r["pico_visto"] <= 4
            assert 0 < r["gets"] <= r["gets_fim"] and r["escritos"] <= r["escritos_fim"]
            faixas = [tuple(map(int, x.split("-"))) for x in r["faixas"].split("_")]
            assert r["gets"] == len(faixas) and faixas[0][0] == r["destino"]
            assert all(0 <= inicio <= fim < r["total"] for inicio, fim in faixas)
            if layout == "final" and r["alvo_us"] == 0:
                assert r["cursor"] > 0 and r["guardou"] == int(lado == "S")
                assert faixas[1] == (r["cues"], r["total"] - 1)
                assert r["ativos_get_indice"] == (2 if lado == "S" else 1)
                assert r["ativos_abertura_indice"] == (-1 if perfil == "invalido" else r["ativos_get_indice"])
                if perfil in ("cancelar", "invalido"):
                    assert r["reutilizou"] == 0 and r["saltos"] == str(r["cues"])
                else:
                    assert r["reutilizou"] == int(lado == "S")
                    assert r["saltos"] == f'{r["cues"]}_{r["cursor"]}'
                    if lado == "N":
                        assert faixas[2][0] == r["cursor"]
            else:
                assert r["guardou"] == r["reutilizou"] == 0 and r["saltos"] == "-"
            if falha:
                assert r["sha256"] == r["sequencia"] == "-" and r["amostra_ns"] == -1
                # R repete três vezes o GET integral do índice se o total divergir.
                if perfil == "invalido":
                    assert r["gets"] == 4 and faixas[1:] == [faixas[1]] * 3
                else:
                    assert r["gets"] == 2
                if perfil != "truncado":
                    assert r["bytes"] == r["cursor"]
                continue
            assert 0 < r["primeira_ns"] <= r["amostra_ns"]
            for campo in ("sha256", "sequencia"):
                assert len(r[campo]) == 64 and int(r[campo], 16) >= 0
            if r["alvo_us"]:
                assert r["mapa_us"] == r["pts_us"] <= r["alvo_us"]
                if r["alvo_us"] in (17_250_000, 24_250_000):
                    assert r["gets"] == r["gets_fim"] == 1
            elif r["amostra"] == 1:
                assert r["gets"] == (1 if layout == "frente" else 3 if lado == "N" else 2)
        if not falha:
            for campo in ("amostra_ns", "bytes", "gets", "escritos"):
                v = [r[campo] for r in grupo[:3]]
                assert v == sorted(v)
    for alvo, ordem in QUADROS + BUSCAS:
        g = [r for r in linhas if (r["alvo_us"], r["amostra"]) == (alvo, ordem)]
        for k in ("pts_us", "tamanho", "sha256", "sequencia", "bytes"):
            assert len({r[k] for r in g}) == 1, (alvo, ordem, k)
        print(alvo, ordem, g[0]["pts_us"], g[0]["bytes"], g[0]["sha256"])
    print(len(sessoes), "sessões", len(linhas), "linhas", Counter(v[0]["estado"] for v in sessoes.values()))
    return linhas


def resumir(linhas):
    print("layout atraso perfil lado amostra_ms GETs bytes_socket (1, 8 e 24)")
    for layout, atraso, perfil in CASOS:
        for lado in "NS":
            grupo = [r for r in linhas if (r["layout"], r["atraso_ms"], r["perfil"],
                     r["lado"], r["alvo_us"]) == (layout, atraso, perfil, lado, 0)]
            if grupo[0]["estado"] != "ok":
                print(layout, atraso, perfil, lado, grupo[0]["estado"])
                continue
            def med(k, n):
                return median(r[k] for r in grupo if r["amostra"] == n)
            print(layout, atraso, perfil, lado,
                  *(round(med("amostra_ns", n)/1e6, 2) for n in (1, 8, 24)),
                  *(med(k, n) for k in ("gets", "escritos") for n in (1, 8, 24)))
    print("Ganho pareado N menos S, ms por marco (mín., mediana, máx.)")
    for layout, atraso, perfil in CASOS:
        if perfil not in {"normal", "pausa4", "pausa96"}:
            continue
        marcos = []
        for n in (1, 8, 24):
            pares = defaultdict(dict)
            for r in linhas:
                if (r["layout"], r["atraso_ms"], r["perfil"], r["alvo_us"], r["amostra"]) == (
                        layout, atraso, perfil, 0, n):
                    pares[r["bloco"], (r["posicao"] - 1) // 2][r["lado"]] = r["amostra_ns"]
            assert len(pares) == 4
            ganhos = [(p["N"] - p["S"]) / 1e6 for p in pares.values()]
            marcos.append(tuple(round(f(ganhos), 2) for f in (min, median, max)))
        print(layout, atraso, perfil, *marcos)


if __name__ == "__main__":
    resumir(conferir(Path(sys.argv[1])))
