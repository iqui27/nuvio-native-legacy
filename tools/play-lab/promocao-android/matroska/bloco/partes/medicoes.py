"""Validar as sessões sem instalar nada e sem executar o aplicativo."""
from collections import Counter
import csv
from itertools import groupby
from pathlib import Path
import sys

from execucao import ALVOS, CAMPOS, CASOS, DEFESAS, plano

M = 1 << 20
TEXTO = {"ordem", "lado", "estado", "perfil", "midia", "sha256", "sequencia", "faixas",
         "esperas", "caso", "erro"}


def decompor(campo):
    return [tuple(map(int, t.split("-"))) for t in campo.split("_")]


def validar_defesas(linhas):
    assert [(r["rodada"], r["caso"]) for r in linhas] == [
        (i, c) for i, lista in enumerate((DEFESAS, reversed(DEFESAS)), 1) for c in lista]
    for r in linhas:
        c = r["caso"]
        sonda = M//4 if c == "curta" else M
        assert r["sonda"] == sonda
        assert r["executores"] > 0 and r["ativos"] == r["outra"] == 0 and r["vagas"] == 4
        assert r["iniciadas"] == r["encerradas"] and r["iniciadas"] > 0
        assert 0 <= r["prefixo"] <= r["bytes"]
        if c in ("inteiro", "sem_etag", "fraca", "curta", "retry_antes"):
            assert r["estado"] == "ok" and r["erro"] == "nenhum"
            assert r["bytes"] > 60*M if c == "inteiro" else r["bytes"] == sonda+65_536+12_345
            if c in ("sem_etag", "fraca"):
                assert r["prefixo"] == 0
            else:
                assert r["prefixo"] >= 65_536
            assert r["primeiro"] == (2 if c == "retry_antes" else 1)
        elif c in ("interromper_antes", "interromper_depois", "fechar_depois"):
            assert r["estado"] == "cancelado" and r["erro"] == "Cancelamento" and r["primeiro"] == 1
            assert r["prefixo"] == (0 if c == "interromper_antes" else 65_536)
            assert r["bytes"] == sonda + r["prefixo"]
            assert 0 < r["cancelamento_ns"] <= r["espera_fechamento_ns"]
        else:
            assert r["estado"] == "rejeitado" and r["erro"] != "nenhum"
            if c == "truncada":
                assert r["bytes"] == sonda+65_536 and r["prefixo"] == 65_536 and r["primeiro"] == 1
            elif c == "mudou_seguinte":
                assert sonda+65_536 <= r["bytes"] <= sonda+4*M and r["prefixo"] >= 65_536
                assert r["primeiro"] == 1
            else:
                assert r["prefixo"] == 0 and r["bytes"] <= sonda
            if c in ("url", "pedido", "sonda_trocada"):
                assert r["bytes"] == 4 and r["gets"] == (2 if c == "sonda_trocada" else 1)
            if c == "retry_mudou":
                assert r["primeiro"] == 2
    print(len(linhas), "controles de falha, EOF e interrupção", Counter(r["estado"] for r in linhas))


def validar(g):
    a, z = g[0], g[-1]
    perfil, lado = a["perfil"], a["lado"]
    estado = {"cancelar": "cancelado", "bloco_curto": "rejeitado"}.get(perfil, "ok")
    assert tuple(r["alvo_us"] for r in g) == (ALVOS if estado == "ok" else (0,))
    assert a["videos"] == 1 and a["pts_video_us"] == 0 and a["gets"] >= 3
    assert a["pedaco_bytes"] == 4*M
    if a["midia"] != "alta":
        assert a["contatos"] == 0 and a["gets"] == 3
    assert a["inicio_link_ns"] >= a["atraso_ms"] * 10**6
    pedidos = decompor(a["faixas"])
    esperas = decompor(a["esperas"])
    assert len(pedidos) == a["gets_fim"] and len(pedidos) >= 3
    assert sum(p[5] for p in pedidos) == a["escritos_fim"]
    assert max(p[4] for p in pedidos) == a["ultimo_pacote_ns"]
    assert [p[3] for p in pedidos] == sorted(p[3] for p in pedidos)
    teto = a["limite_individual_bps"]
    assert teto == (a["taxa_mib"] * M // 4 if perfil == "limitada" else 0)
    possiveis = {0}
    for i, f, ultimo, t, u, b, s in pedidos:
        assert 0 <= i <= ultimo <= f < a["total"] and 0 <= b <= ultimo-i+1 and t > 0
        assert (u == 0 and b == 0) or (u >= s >= t + a["atraso_ms"]*10**6 and b > 0)
        if teto and b:
            assert b * 10**9 <= (u-s) * teto
        if b < ultimo-i+1:
            assert b % 16_384 == 0
            possiveis |= {x + min(16_384, ultimo-i+1-b) for x in possiveis}
    assert a["reservados"] - a["escritos_fim"] in possiveis
    assert a["escritos_fim"] >= a["bytes_eventos"]
    assert pedidos[0][:2] == (0, M-1)
    assert pedidos[1][:3] == (a["cues"], a["total"]-1, a["total"]-1)
    assert pedidos[2][:2] == (a["cursor"], a["cursor"]+M-1)
    base = a["fim_sonda"]
    probe = M//4 if perfil == "sonda_curta" else M
    assert a["cursor"] == a["inicio_sonda"] and base == pedidos[2][2]+1
    assert pedidos[0][2]+1 == base-a["cursor"] == probe
    assert 0 < a["primeiro_bytes"] <= a["ate32_bytes"] < a["ate128_bytes"]
    assert M//32 <= a["ate32_bytes"] < M//8 <= a["ate128_bytes"]
    assert 0 < a["inicio_retorno_ns"] <= a["primeiro_ns"] <= a["ate32_ns"] < a["ate128_ns"]
    assert a["primeiro_ns"] <= a["extrator_primeiro_ns"] < a["extrator128_ns"]
    assert a["ate128_ns"] <= a["extrator128_ns"] < a["inicio_close_ns"]
    for i, f, ultimo, t, *_ in pedidos[3:]:
        assert t >= a["ate128_ns"]
        assert i >= base and (i-base) % (4*M) == 0 and f+1 == min(i+4*M, a["total"])
        assert ultimo == f - int(perfil == "bloco_curto" and i == base)
    if perfil == "bloco_curto":
        assert sum(p[0] == base for p in pedidos) == 3
    elif perfil != "cancelar":
        assert sum(p[0] == base for p in pedidos) == 1
    assert sum(e[7] for e in esperas) == a["prefixo_sessao"]
    assert sum(e[6] for e in esperas) == a["leituras_sessao"]
    assert sum(e[4] for e in esperas) == a["espera_sessao_ns"]
    assert max(e[5] for e in esperas) == a["maior_espera_sessao_ns"]
    for pos, de, dur, pronta, soma, maior, leituras, prefixo in esperas:
        assert 0 < de <= de+dur <= a["inicio_close_ns"] and pronta in (0, 1)
        assert 0 <= maior <= soma and 0 <= leituras <= prefixo < 4*M
        assert (leituras == 0) == (prefixo == 0)
        if lado == "N" or pronta:
            assert prefixo == 0
    assert all(x[1]+x[2] <= y[1] for x, y in zip(esperas, esperas[1:]))
    if estado == "ok":
        fim = a["bytes_eventos"] - (a["total"] - a["cues"])
        assert [e[0] for e in esperas] == list(range(base, fim, 4*M))
        faixas = {p[0]: p for p in pedidos}
        assert len(faixas) == len(pedidos)
        for e in esperas:
            p = faixas[e[0]]
            tamanho = p[1]-p[0]+1
            consumido = min(tamanho, fim - p[0])
            assert e[7] <= consumido <= p[5]
            # Inclusive no último bloco, N precisa da resposta inteira. Em C
            # só falta a cauda se todos os bytes usados vieram do prefixo.
            if lado == "N" or consumido == tamanho or e[7] < consumido:
                assert p[5] == tamanho
        assert z["contatos"] == len(esperas) and z["bytes"] == z["bytes_eventos"]
        for k in ("instante_ns", "bytes", "escritos", "gets", "videos", "audios", "contatos",
                  "inicio_ideal_ns", "gargalo_ns", "anterior_us", "ordem_gargalo"):
            v = [r[k] for r in g]
            assert v == sorted(v)
    else:
        assert len(esperas) == 1 and esperas[0][0] == base and esperas[0][3] == 0
        assert a["bytes_eventos"] == base + a["total"] - a["cues"]
        assert a["prefixo_sessao"] == 0
    comuns = ("total", "cues", "cursor", "inicio_sonda", "fim_sonda", "pedaco_bytes",
              "gets_fim", "escritos_fim", "reservados", "inicio_link_ns", "fim_link_ns",
              "inicio_retorno_ns", "inicio_close_ns", "fechado_ns", "ultimo_pacote_ns",
              "encerrado_ns", "pico", "bytes_eventos", "limite_individual_bps", "primeira_ns",
              "primeiro_ns", "primeiro_bytes", "ate32_ns", "ate32_bytes", "ate128_ns",
              "ate128_bytes", "extrator_primeiro_ns", "extrator128_ns", *CAMPOS[-4:])
    for r in g:
        assert all(r[k] == a[k] for k in comuns) and r["estado"] == estado
        if r is not a:
            assert r["esperas"] == r["faixas"] == "idem"
        assert r["inicios"] == r["encerramentos"] == 3
        assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 < r["pico"] <= 4
        assert r["gets"] == sum(p[3] <= r["instante_ns"] for p in pedidos)
        assert r["contatos"] == sum(e[1]+e[2] <= r["instante_ns"] for e in esperas)
        assert r["escritos"] <= r["escritos_fim"] <= r["reservados"]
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


def conferir(caminho):
    if not __debug__:
        raise RuntimeError("Não usar -O nas verificações")
    with caminho.open(encoding="ascii", newline="") as f:
        arq = csv.DictReader(f)
        linhas = [{k: v if k in TEXTO else int(v) for k, v in r.items()} for r in arq]
    if "caso" in linhas[0]:
        validar_defesas(linhas)
        return []
    assert arq.fieldnames == CAMPOS
    midia = linhas[0]["midia"]
    grupos = [(chave, list(g)) for chave, g in groupby(linhas, lambda r: tuple(r[k] for k in CAMPOS[:8]))]
    assert [k for k, g in grupos] == list(plano(midia))
    for _, g in grupos:
        validar(g)
    for alvo in ALVOS:
        g = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("videos", "audios", "video_us", "audio_us", "pts_video_us",
                  "bytes", "sha256", "sequencia", "cursor", "cues", "total"):
            assert len({r[k] for r in g}) == 1, (alvo, k)
    print(midia, len(grupos), "sessões", len(linhas), "marcos", Counter(g[0]["estado"] for _, g in grupos))
    return [g for _, g in grupos]


if __name__ == "__main__":
    conferir(Path(sys.argv[1]))
