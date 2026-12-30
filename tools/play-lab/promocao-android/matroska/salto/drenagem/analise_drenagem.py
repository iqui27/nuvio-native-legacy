"""Critérios de integridade, custo dos recuos e comparação pareada de N e D."""
from collections import Counter, defaultdict
import csv
from pathlib import Path
from statistics import median
import sys
from serie_drenagem import CAMPOS, CASOS, ORDENS

QUADROS = [(0, 1), (0, 8), (0, 24)]
BUSCAS = [(17_250_000, 1), (24_250_000, 1), (47_250_000, 1)]


def validar_entrada(r, lado, layout, perfil, falha):
    drenagem = lado == "D" and layout == "final"
    assert r["guardou"] == int(drenagem)
    assert r["esperados"] == ((1 << 20) - r["cursor"] if drenagem else 0)
    assert 0 <= r["copiados"] <= r["esperados"] <= 1_048_576
    assert r["erro_auxiliar"] in (0, 1, 2)
    if layout == "final":
        assert r["cursor"] > 0 and r["ate_indice_ns"] > 0
        assert r["ativos_get_indice"] == (2 if drenagem else 1)
        assert r["ativos_abertura_indice"] == (-1 if perfil == "invalido" else r["ativos_get_indice"])
        assert r["saltos"] == (str(r["cues"]) if falha else f'{r["cues"]}_{r["cursor"]}')
        assert (r["decisao_ns"] >= 0) == (not falha)
    else:
        assert r["ate_indice_ns"] == r["decisao_ns"] == -1
    if not drenagem:
        assert r["disponiveis"] == r["janela_ns"] == r["consulta_ns"] == -1
        assert r["completa_ns"] == r["apos_cancelar_ns"] == -1
        assert r["reutilizou"] == 0
        return
    assert r["apos_cancelar_ns"] >= 0
    if falha:
        assert r["disponiveis"] == r["janela_ns"] == r["consulta_ns"] == -1
        assert r["reutilizou"] == 0
        return
    assert 0 <= r["disponiveis"] <= r["copiados"]
    assert r["janela_ns"] > 0 and 0 <= r["consulta_ns"] <= r["decisao_ns"]
    pronta = 0 < r["completa_ns"] <= r["janela_ns"]
    assert r["reutilizou"] == int(pronta)
    if pronta:
        assert r["copiados"] == r["disponiveis"] == r["esperados"]
        assert r["erro_auxiliar"] == 0
    if perfil == "truncado":
        assert not pronta and r["copiados"] <= 4096 - r["cursor"]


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
        ordem = ORDENS[bloco - 1]
        lado = ordem[pos - 1]
        falha = {"cancelar": "cancelado", "invalido": "faixa_invalida"}.get(perfil)
        inicio = grupo[0]
        validar_entrada(inicio, lado, layout, perfil, falha)
        esperadas = [(0, 0)] if falha else QUADROS + (BUSCAS if perfil == "normal" else [])
        assert [(r["alvo_us"], r["amostra"]) for r in grupo] == esperadas
        for r in grupo:
            assert r["ordem"] == ordem and r["lado"] == lado and r["estado"] == (falha or "ok")
            assert r["inicios"] == r["encerramentos"]
            assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 <= r["pico_visto"] <= 4
            assert 0 < r["gets"] <= r["gets_fim"] and r["escritos"] <= r["escritos_fim"]
            faixas = [tuple(map(int, x.split("-"))) for x in r["faixas"].split("_")]
            assert r["gets"] == len(faixas) and faixas[0][0] == r["destino"]
            assert all(0 <= a <= z < r["total"] for a, z in faixas)
            if r["alvo_us"] == 0 and layout == "final":
                assert faixas[0] == (0, (1 << 20) - 1)
                assert faixas[1] == (r["cues"], r["total"] - 1)
                for k in ("guardou", "reutilizou", "cursor", "saltos", *CAMPOS[-10:]):
                    assert r[k] == inicio[k]
                if not falha and not r["reutilizou"]:
                    assert faixas[2][0] == r["cursor"]
            else:
                assert r["guardou"] == r["reutilizou"] == 0 and r["saltos"] == "-"
            if falha:
                assert r["sha256"] == r["sequencia"] == "-" and r["amostra_ns"] == -1
                assert r["bytes"] == r["cursor"]
                assert r["gets"] == (4 if perfil == "invalido" else 2)
                assert all(intervalo == faixas[1] for intervalo in faixas[1:])
                continue
            if r["alvo_us"]:
                assert r["mapa_us"] == r["pts_us"] <= r["alvo_us"]
                if r["alvo_us"] in (17_250_000, 24_250_000):
                    assert r["gets"] == r["gets_fim"] == 1
            elif r["amostra"] == 1:
                assert r["gets"] == (1 if layout == "frente" else 2 if r["reutilizou"] else 3)
            assert 0 < r["primeira_ns"] <= r["amostra_ns"]
            for campo in ("sha256", "sequencia"):
                assert len(r[campo]) == 64 and int(r[campo], 16) >= 0
        if not falha:
            for campo in ("amostra_ns", "bytes", "gets", "escritos"):
                valores = [r[campo] for r in grupo[:3]]
                assert valores == sorted(valores)
    for alvo, ordem in QUADROS + BUSCAS:
        g = [r for r in linhas if (r["alvo_us"], r["amostra"]) == (alvo, ordem)]
        for k in ("pts_us", "tamanho", "sha256", "sequencia", "bytes"):
            assert len({r[k] for r in g}) == 1, (alvo, ordem, k)
        print(alvo, ordem, g[0]["pts_us"], g[0]["bytes"], g[0]["sha256"])
    print(len(sessoes), "sessões", len(linhas), "linhas", Counter(v[0]["estado"] for v in sessoes.values()))
    return linhas


def resumir(linhas):
    print("Adoções, tempo N-D (1/8/24), bytes escritos até a 1ª N/D, cópia D, decisão D (us)")
    for layout, atraso, perfil in CASOS:
        g = [r for r in linhas if (r["layout"], r["atraso_ms"], r["perfil"], r["alvo_us"]) ==
             (layout, atraso, perfil, 0)]
        primeira = [r for r in g if r["amostra"] in (0, 1)]
        d = [r for r in primeira if r["lado"] == "D"]
        ganhos = []
        if primeira[0]["estado"] == "ok":
            for n in (1, 8, 24):
                pares = defaultdict(dict)
                for r in g:
                    if r["amostra"] == n:
                        pares[r["bloco"], (r["posicao"] - 1) // 2][r["lado"]] = r["amostra_ns"]
                assert len(pares) == 4
                ganhos.append(round(median(p["N"] - p["D"] for p in pares.values())/1e6, 2))
        print(layout, atraso, perfil, sum(r["reutilizou"] for r in d), ganhos or primeira[0]["estado"],
              *(int(median(r["escritos"] for r in primeira if r["lado"] == l)) for l in "ND"),
              int(median(r["copiados"] for r in d)), round(median(r["decisao_ns"] for r in d)/1e3, 2))


if __name__ == "__main__":
    resumir(conferir(Path(sys.argv[1])))
