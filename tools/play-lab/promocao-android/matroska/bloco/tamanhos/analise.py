"""Validação sem Android. Preserva os trios 4/2/1 e as medições comprimidas por sessão."""
from collections import Counter, defaultdict
import csv
from itertools import groupby
from pathlib import Path
from statistics import median
import sys

from serie import ALVOS, CAMPOS, CASOS, ORDENS, plano

M = 1 << 20
TEXTO = {"ordem", "estado", "perfil", "midia", "sha256", "sequencia", "faixas", "esperas"}


def decompor(campo):
    return [tuple(map(int, s.split("-"))) for s in campo.split("_")]


def conferir_faixas(r):
    pedidos = decompor(r["faixas"])
    esperas = decompor(r["esperas"])
    pedaco = r["pedaco_bytes"]
    assert r["mib"] in (1, 2, 4) and pedaco == r["mib"] * M
    assert len(pedidos) == r["gets_fim"] and len(pedidos) >= 3
    assert sum(p[5] for p in pedidos) == r["escritos_fim"]
    assert max(p[4] for p in pedidos) == r["ultimo_pacote_ns"]
    assert [p[3] for p in pedidos] == sorted(p[3] for p in pedidos)
    teto = r["limite_individual_bps"]
    assert teto == (r["taxa_mib"] * M // 4 if r["perfil"] == "limitada" else 0)
    for i, f, z, t, u, b, s in pedidos:
        assert 0 <= i <= z <= f < r["total"] and 0 <= b <= z-i+1 and t > 0
        assert (u == 0 and b == 0) or (u >= s >= t + r["atraso_ms"]*10**6 and b > 0)
        if teto and b:
            assert b * 10**9 <= (u-s) * teto
    assert pedidos[0][:2] == (0, M-1)
    assert pedidos[1][:3] == (r["cues"], r["total"]-1, r["total"]-1)
    assert pedidos[2][:2] == (r["cursor"], r["cursor"]+M-1)
    base = r["fim_sonda"]
    probe = M//4 if r["perfil"] == "sonda_curta" else M
    assert r["cursor"] == r["inicio_sonda"] and base == pedidos[2][2]+1
    assert pedidos[0][2]+1 == base-r["cursor"] == probe
    assert 0 < r["primeiro_bytes"] <= r["ate32_bytes"] < r["ate128_bytes"]
    assert M//32 <= r["ate32_bytes"] < M//8 <= r["ate128_bytes"]
    assert 0 < r["inicio_retorno_ns"] <= r["primeiro_ns"] <= r["ate32_ns"] < r["ate128_ns"]
    assert r["primeiro_ns"] <= r["extrator_primeiro_ns"] < r["extrator128_ns"]
    assert r["ate128_ns"] <= r["extrator128_ns"] < r["inicio_close_ns"]
    for i, f, z, t, *_ in pedidos[3:]:
        assert t >= r["ate128_ns"]
        assert i >= base and (i-base) % pedaco == 0 and f+1 == min(i+pedaco, r["total"])
        assert z == f - int(r["perfil"] == "bloco_curto" and i == base)
    if r["perfil"] == "bloco_curto":
        assert sum(p[0] == base for p in pedidos) == 3
    elif r["perfil"] != "cancelar":
        assert sum(p[0] == base for p in pedidos) == 1
    if r["estado"] == "ok":
        fim = r["bytes_eventos"] - (r["total"] - r["cues"])
        posicoes = list(range(base, fim, pedaco))
        assert [e[0] for e in esperas] == posicoes
        faixas = {p[0]: p for p in pedidos}
        assert len(faixas) == len(pedidos)
        for pos in posicoes:
            q = faixas[pos]
            assert q[5] == q[1]-q[0]+1
    else:
        assert len(esperas) == 1 and esperas[0][0] == base
        assert r["bytes_eventos"] == base + r["total"] - r["cues"]
        if r["perfil"] == "cancelar":
            assert esperas[0][3] == 0
    assert all(0 < de <= de+dur <= r["inicio_close_ns"] and pronta in (0, 1)
               for pos, de, dur, pronta in esperas)
    assert all(a[1]+a[2] <= b[1] for a, b in zip(esperas, esperas[1:]))
    return pedidos, esperas


def sessao(g):
    ini = g[0]
    estado = {"cancelar": "cancelado", "bloco_curto": "rejeitado"}.get(ini["perfil"], "ok")
    assert tuple(r["alvo_us"] for r in g) == (ALVOS if estado == "ok" else (0,))
    assert ini["videos"] == 1 and ini["pts_video_us"] == 0 and ini["gets"] >= 3
    if ini["midia"] != "alta":
        assert ini["contatos"] == 0 and ini["gets"] == 3
    if (ini["total"], ini["cues"]) == (68_301_250, 68_300_298):
        assert ini["bytes"] == 96_178
        assert ini["sha256"] == "696aebe535e1f07f045e2aeb108f00c291688878c78f699c6ad2182c2e911b2b"
    assert ini["inicio_link_ns"] >= ini["atraso_ms"] * 10**6
    pedidos, esperas = conferir_faixas(ini)
    comuns = ("total", "cues", "cursor", "inicio_sonda", "fim_sonda", "pedaco_bytes",
              "gets_fim", "escritos_fim", "reservados", "inicio_link_ns", "fim_link_ns",
              "inicio_retorno_ns", "inicio_close_ns", "fechado_ns", "ultimo_pacote_ns",
              "encerrado_ns", "pico", "bytes_eventos", "limite_individual_bps", "primeira_ns",
              "primeiro_ns", "primeiro_bytes", "ate32_ns", "ate32_bytes", "ate128_ns",
              "ate128_bytes", "extrator_primeiro_ns", "extrator128_ns")
    for r in g:
        assert r["estado"] == estado and all(r[k] == ini[k] for k in comuns)
        if r is not ini:
            assert r["faixas"] == r["esperas"] == "idem"
        assert r["inicios"] == r["encerramentos"] == 3
        assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 < r["pico"] <= 4
        assert r["gets"] == sum(p[3] <= r["instante_ns"] for p in pedidos)
        assert r["contatos"] == sum(e[1]+e[2] <= r["instante_ns"] for e in esperas)
        assert r["escritos"] <= r["escritos_fim"] <= r["reservados"]
        assert r["reservados"] - r["escritos_fim"] <= 16_384 * len(pedidos)
        assert 0 < r["primeira_ns"] <= r["instante_ns"] <= r["inicio_close_ns"]
        assert r["inicio_close_ns"] <= r["fechado_ns"] <= r["encerrado_ns"]
        assert r["ultimo_pacote_ns"] <= r["encerrado_ns"]
        taxa = r["taxa_mib"] * M
        assert r["reservados"] * 10**9 <= (r["fim_link_ns"] - r["inicio_link_ns"]) * taxa
        assert r["escritos"] * 10**9 <= (r["instante_ns"] - r["inicio_link_ns"]) * taxa
        assert r["escritos_retorno"] * 10**9 <= (r["instante_ns"] - r["inicio_retorno_ns"]) * taxa
        assert r["instante_ns"] - r["alvo_us"] * 1000 <= r["inicio_ideal_ns"] <= r["instante_ns"]
        assert r["inicio_ideal_ns"] == r["gargalo_ns"] - r["anterior_us"] * 1000
        assert 0 < r["gargalo_ns"] <= r["instante_ns"] and 0 <= r["anterior_us"] <= r["alvo_us"]
        assert 1 <= r["ordem_gargalo"] <= r["videos"] + r["audios"]
        if r["alvo_us"]:
            assert min(r["video_us"], r["audio_us"]) >= r["alvo_us"]
        for k in ("sha256", "sequencia"):
            assert len(r[k]) == 64 and int(r[k], 16) >= 0
    if estado == "ok":
        assert g[-1]["bytes_eventos"] == g[-1]["bytes"] and g[-1]["contatos"] == len(esperas)
        for k in ("instante_ns", "bytes", "escritos", "gets", "videos", "audios", "contatos",
                  "inicio_ideal_ns", "gargalo_ns", "anterior_us", "ordem_gargalo"):
            valores = [r[k] for r in g]
            assert valores == sorted(valores)


def conferir(caminho):
    with caminho.open(encoding="ascii", newline="") as arquivo:
        leitor = csv.DictReader(arquivo)
        assert leitor.fieldnames == CAMPOS
        linhas = [{k: v if k in TEXTO else int(v) for k, v in r.items()} for r in leitor]
    rotulo = linhas[0]["midia"]
    assert rotulo in CASOS
    grupos = [(chave, list(g)) for chave, g in groupby(linhas, lambda r: tuple(r[k] for k in CAMPOS[:8]))]
    assert [k for k, g in grupos] == list(plano(rotulo))
    assert len(set(ORDENS)) == 6 and all(sorted(o) == list("124") for o in ORDENS)
    for _, g in grupos:
        sessao(g)
    for alvo in ALVOS:
        g = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("videos", "audios", "video_us", "audio_us", "pts_video_us",
                  "bytes", "sha256", "sequencia", "cursor", "cues", "total"):
            assert len({r[k] for r in g}) == 1, (alvo, k)
        r = g[0]
        print(alvo, r["videos"], r["audios"], r["video_us"], r["audio_us"], r["bytes"], r["sequencia"])
    print(rotulo, len(grupos), "sessões", len(linhas), "marcos", Counter(g[0]["estado"] for _, g in grupos))
    return [g for _, g in grupos]


def pico_gets(faixas, largura_ns):
    # Janela móvel semiaberta, incluindo os GETs recebidos após o início de close.
    datas = [p[3] for p in faixas]
    esquerda = 0
    pico = 0
    for direita, t in enumerate(datas):
        while t - datas[esquerda] >= largura_ns:
            esquerda += 1
        pico = max(pico, direita-esquerda+1)
    return pico


def resumir(grupos):
    cenarios = defaultdict(list)
    for g in grupos:
        r = g[0]
        cenarios[r["midia"], r["taxa_mib"], r["atraso_ms"], r["perfil"], r["mib"]].append(g)
    for (midia, taxa, atraso, perfil, mib), gs in cenarios.items():
        finais = [g[-1] for g in gs]
        esperas = [decompor(g[0]["esperas"]) for g in gs]
        faixas = [decompor(g[0]["faixas"]) for g in gs]
        r = dict(midia=midia, taxa_mib=taxa, atraso_ms=atraso, perfil=perfil, mib=mib, sessoes=len(gs))
        for i, alvo in enumerate(ALVOS):
            amostras = [g[i] for g in gs if len(g)>i]
            for campo, chave in (("instante_ns", "t"), ("inicio_ideal_ns", "ideal"), ("gets", "gets"),
                                 ("escritos", "escritos"), ("contatos", "contatos")):
                r[f"{chave}_{alvo}"] = median(s[campo] for s in amostras) if amostras else ""
        for i, nome in ((2, "1500"), (3, "2500"), (4, "5000")):
            delta = [max(0, g[-1]["inicio_ideal_ns"] - g[i]["instante_ns"]) for g in gs if len(g)>i]
            r["faltas_" + nome] = sum(d > 0 for d in delta) if delta else ""
            r["deficit_" + nome] = median(delta) if delta else ""
        r.update(primeira_espera_ns=median(e[0][2] for e in esperas),
                 pior_espera_ns=median(max(p[2] for p in e) for e in esperas),
                 soma_esperas_ns=median(sum(p[2] for p in e) for e in esperas),
                 gets_fim=median(s["gets_fim"] for s in finais),
                 escritos_fim=median(s["escritos_fim"] for s in finais),
                 escritos_alem_extrator=median(s["escritos_fim"] - s["bytes_eventos"] for s in finais),
                 pico_gets_1s=max(pico_gets(f, 10**9) for f in faixas),
                 pico_gets_10s=max(pico_gets(f, 10*10**9) for f in faixas),
                 taxa_retorno_bytes_s=round(median(s["escritos_retorno"] * 10**9 /
                                                   (s["instante_ns"]-s["inicio_retorno_ns"]) for s in finais)),
                 pico=max(s["pico"] for s in finais))
        yield r


def comparar(grupos):
    trios = defaultdict(dict)
    for g in grupos:
        r = g[0]
        trios[r["midia"], r["taxa_mib"], r["atraso_ms"], r["perfil"], r["rodada"], r["ordem"]][r["mib"]] = g
    for (midia, taxa, atraso, perfil, rodada, ordem), trio in trios.items():
        assert set(trio) == {1, 2, 4}
        for mib in (2, 1):
            for a, b in zip(trio[4], trio[mib]):
                assert a["alvo_us"] == b["alvo_us"]
                yield dict(midia=midia, taxa_mib=taxa, atraso_ms=atraso, perfil=perfil, rodada=rodada, ordem=ordem,
                           mib=mib, alvo_us=a["alvo_us"], ganho_ns=a["instante_ns"]-b["instante_ns"],
                           ganho_ideal_ns=a["inicio_ideal_ns"]-b["inicio_ideal_ns"],
                           delta_gets=b["gets"]-a["gets"], delta_escritos=b["escritos"]-a["escritos"],
                           delta_gets_fim=b["gets_fim"]-a["gets_fim"],
                           delta_escritos_fim=b["escritos_fim"]-a["escritos_fim"])


def escrever(nome, linhas):
    with Path(nome).open("x", encoding="ascii", newline="") as arq:
        w = csv.DictWriter(arq, fieldnames=tuple(linhas[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(linhas)


if __name__ == "__main__":
    if len(sys.argv) not in (2, 4):
        raise SystemExit("Uso: analise.py captura.csv [RESUMO_NOVO COMPARACOES_NOVAS]")
    sessoes = conferir(Path(sys.argv[1]))
    resumo = list(resumir(sessoes))
    for r in resumo:
        print(r["taxa_mib"], r["atraso_ms"], r["perfil"], r["mib"], "marco e ideal ns",
              r["t_16000000"], r["ideal_16000000"], "GET e bytes até fechar", r["gets_fim"], r["escritos_fim"])
    if len(sys.argv) == 4:
        escrever(sys.argv[2], resumo)
        escrever(sys.argv[3], list(comparar(sessoes)))
