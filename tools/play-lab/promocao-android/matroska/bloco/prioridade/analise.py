"""Confere o CSV integral sem JVM. Tempos de espera usam o contato real no f.get()."""
from collections import Counter, defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from serie import ALVOS, CAMPOS, CASOS, ORDENS, REDES

MIB = 1 << 20
PEDACO = 4 * MIB


def decompor(campo):
    if campo == "nenhum":
        return []
    return [tuple(map(int, valor.split("-"))) for valor in campo.split("_")]


def leituras(r):
    # Pedido do servidor em ns. Última coluna é o começo do serviço deste corpo.
    pedidos = decompor(r["faixas"])
    esperas = decompor(r["esperas"])
    assert len(pedidos) == r["gets_fim"] and len(pedidos) >= 3
    assert all(0 <= i <= z <= f < r["total"] and 0 <= b <= z-i+1 and t > 0
               for i, f, z, t, u, b, s in pedidos)
    assert all((u == 0 and b == 0) or (u >= s >= t + r["atraso_ms"] * 10**6 and b > 0)
               for i, f, z, t, u, b, s in pedidos)
    assert [p[3] for p in pedidos] == sorted(p[3] for p in pedidos)
    assert pedidos[1][:3] == (r["cues"], r["total"]-1, r["total"]-1)
    assert 0 < r["primeiro_bytes"] <= r["ate32_bytes"] < r["ate128_bytes"]
    assert 32*1024 <= r["ate32_bytes"] < 128*1024 <= r["ate128_bytes"]
    assert 0 < r["inicio_retorno_ns"] <= r["primeiro_ns"] <= r["ate32_ns"] < r["ate128_ns"]
    assert r["primeiro_ns"] <= r["extrator_primeiro_ns"] < r["extrator128_ns"]
    assert r["ate128_ns"] <= r["extrator128_ns"] < r["inicio_close_ns"]
    assert sum(p[5] for p in pedidos) == r["escritos_fim"]
    assert max(p[4] for p in pedidos) == r["ultimo_pacote_ns"]
    teto = r["limite_individual_bps"]
    assert teto == (r["taxa_mib"] * MIB // 4 if r["perfil"] == "limitada" else 0)
    if teto:
        assert all(b * 10**9 <= (u-s) * teto for i, f, z, t, u, b, s in pedidos if b)
    if r["lado"] == "U":
        assert not esperas and r["inicio_sonda"] == r["fim_sonda"] == -1
        assert r["prioridade"] == r["liberou_ns"] == 0
        assert [p[0] for p in pedidos] == [0, r["cues"], r["cursor"]]
        assert all(p[1] == p[2] == r["total"]-1 for p in pedidos)
        return pedidos, esperas
    assert pedidos[0][:2] == (0, MIB-1)
    assert pedidos[2][:2] == (r["cursor"], r["cursor"]+MIB-1)
    assert r["cursor"] == r["inicio_sonda"] and r["fim_sonda"] == pedidos[2][2]+1
    probe = MIB//4 if r["perfil"] == "sonda_curta" else MIB
    assert pedidos[0][2]+1 == r["fim_sonda"]-r["cursor"] == probe
    assert r["prioridade"] == int(r["lado"] == "P" and probe == MIB)
    base = r["fim_sonda"]
    for i, f, z, t, *_ in pedidos[3:]:
        assert t >= r["ate128_ns"]
        assert i >= base and (i-base) % PEDACO == 0 and f+1 == min(i+PEDACO, r["total"])
        assert z == f - int(r["perfil"] == "bloco_curto" and i == base)
        if r["prioridade"] and i > base:
            assert 0 < r["liberou_ns"] <= t
    primeiros = [p for p in pedidos if p[0] == base]
    if r["perfil"] == "bloco_curto":
        assert len(primeiros) == 3
    elif r["perfil"] != "cancelar":
        assert len(primeiros) == 1
    if r["estado"] == "ok":
        # Descontar os Cues, lidos fora da sequência linear do arquivo.
        fim = r["bytes_eventos"] - (r["total"] - r["cues"])
        posicoes = list(range(base, fim, PEDACO))
        assert [e[0] for e in esperas] == posicoes
        assert len({p[0] for p in pedidos}) == len(pedidos)
        for pos in posicoes:
            [q] = [p for p in pedidos if p[0] == pos]
            assert q[5] == q[1] - q[0] + 1
        if r["prioridade"]:
            assert esperas[0][1]+esperas[0][2] <= r["liberou_ns"] <= esperas[1][1]
    else:
        assert len(esperas) == 1 and esperas[0][0] == base
        assert r["bytes_eventos"] == base + r["total"] - r["cues"]
        if r["perfil"] == "cancelar":
            assert esperas[0][3] == 0
    if not r["prioridade"] or r["estado"] != "ok":
        assert r["liberou_ns"] == 0
    assert all(0 < de <= de+dur <= r["inicio_close_ns"] and pronta in (0, 1)
               for pos, de, dur, pronta in esperas)
    assert all(a[1]+a[2] <= b[1] for a, b in zip(esperas, esperas[1:]))
    return pedidos, esperas


def conferir(caminho):
    with caminho.open(encoding="ascii", newline="") as arquivo:
        leitor = csv.DictReader(arquivo)
        assert leitor.fieldnames == CAMPOS
        texto = {"estado", "ordem", "lado", "perfil", "esperas", "faixas", "sha256", "sequencia"}
        linhas = [{k: v if k in texto else int(v) for k, v in r.items()} for r in leitor]
    sessoes = defaultdict(list)
    for r in linhas:
        sessoes[r["taxa_mib"], r["atraso_ms"], r["perfil"], r["bloco"], r["posicao"]].append(r)
    unica = {r["lado"] for r in linhas} == {"U"}
    ordens = ("U", "U") if unica else ORDENS
    casos = REDES if unica else CASOS
    assert set(sessoes) == {(*c, b, p) for c in casos for b, o in enumerate(ordens, 1)
                            for p in range(1, len(o)+1)}
    for (mib, atraso, perfil, bloco, pos), g in sessoes.items():
        ordem = ordens[bloco-1]
        estado = {"cancelar": "cancelado", "bloco_curto": "rejeitado"}.get(perfil, "ok")
        assert tuple(r["alvo_us"] for r in g) == (ALVOS if estado == "ok" else (0,))
        inicial = g[0]
        pedidos, esperas = leituras(inicial)
        assert inicial["contatos"] == 0 and inicial["gets"] == 3
        assert inicial["videos"] == 1 and inicial["pts_video_us"] == 0
        if (inicial["total"], inicial["cues"]) == (68_301_250, 68_300_298):
            # Mesmo arquivo físico da série N/S. Não recalibrar o hash durante a captura.
            assert inicial["bytes"] == 96_178
            assert inicial["sha256"] == "696aebe535e1f07f045e2aeb108f00c291688878c78f699c6ad2182c2e911b2b"
        assert inicial["inicio_link_ns"] >= atraso * 1_000_000
        for r in g:
            assert r["ordem"] == ordem and r["lado"] == ordem[pos-1] and r["estado"] == estado
            assert r["inicios"] == r["encerramentos"] == 3
            assert r["ativos_fim"] == 0 and r["vagas_fim"] == 4 and 0 < r["pico"] <= 4
            assert r["faixas"] == inicial["faixas"] and r["esperas"] == inicial["esperas"]
            assert r["gets"] == sum(t <= r["instante_ns"] for i, f, z, t, u, b, s in pedidos)
            assert r["contatos"] == sum(de+dur <= r["instante_ns"] for p, de, dur, pronta in esperas)
            assert r["escritos"] <= r["escritos_fim"] <= r["reservados"]
            assert r["reservados"] - r["escritos_fim"] <= 16_384 * len(pedidos)
            assert 0 < r["primeira_ns"] <= r["instante_ns"] <= r["inicio_close_ns"]
            assert r["inicio_close_ns"] <= r["fechado_ns"] <= r["encerrado_ns"]
            assert r["ultimo_pacote_ns"] <= r["encerrado_ns"]
            taxa = mib * MIB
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
            assert g[-1]["bytes_eventos"] == g[-1]["bytes"]
            for k in ("instante_ns", "bytes", "escritos", "gets", "videos", "audios", "contatos",
                      "inicio_ideal_ns", "gargalo_ns", "anterior_us", "ordem_gargalo"):
                valores = [r[k] for r in g]
                assert valores == sorted(valores)
    for alvo in ALVOS:
        g = [r for r in linhas if r["alvo_us"] == alvo]
        for k in ("videos", "audios", "video_us", "audio_us", "pts_video_us",
                  "bytes", "sha256", "sequencia", "cursor", "cues", "total"):
            assert len({r[k] for r in g}) == 1, (alvo, k)
        r = g[0]
        print(alvo, r["videos"], r["audios"], r["video_us"], r["audio_us"], r["bytes"], r["sequencia"])
    print(len(sessoes), "sessões", len(linhas), "marcos", Counter(g[0]["estado"] for g in sessoes.values()))
    return linhas


def parear(linhas):
    pares = defaultdict(lambda: {"N": {}, "P": {}})
    for r in linhas:
        k = r["taxa_mib"], r["atraso_ms"], r["perfil"], r["bloco"], (r["posicao"]+1)//2
        pares[k][r["lado"]][r["alvo_us"]] = r
    registros = []
    for (mib, atraso, perfil, bloco, par), lados in pares.items():
        n, b = lados["N"], lados["P"]
        assert n.keys() == b.keys() and abs(n[0]["posicao"] - b[0]["posicao"]) == 1
        for alvo in n:
            a = n[alvo]
            z = b[alvo]
            registros.append(dict(taxa_mib=mib, atraso_ms=atraso, perfil=perfil, bloco=bloco,
                                  par=par, ordem="NP" if a["posicao"] < z["posicao"] else "PN",
                                  alvo_us=alvo, ganho_ns=a["instante_ns"] - z["instante_ns"],
                                  ganho_ideal_ns=a["inicio_ideal_ns"] - z["inicio_ideal_ns"],
                                  delta_gets=z["gets"] - a["gets"], delta_bytes=z["escritos"] - a["escritos"],
                                  delta_gets_fim=z["gets_fim"] - a["gets_fim"],
                                  delta_bytes_fim=z["escritos_fim"] - a["escritos_fim"],
                                  ganho_fechado_ns=a["fechado_ns"] - z["fechado_ns"],
                                  ganho_ultimo_pacote_ns=a["ultimo_pacote_ns"] - z["ultimo_pacote_ns"]))
    return registros


def resumir(linhas, pares):
    unica = not pares
    for mib, atraso, perfil in (REDES if unica else CASOS):
        caso = lambda r: (r["taxa_mib"], r["atraso_ms"], r["perfil"]) == (mib, atraso, perfil)
        grupo = [r for r in linhas if caso(r)]
        for lado in ("U" if unica else "NP"):
            g = [r for r in grupo if r["lado"] == lado]
            iniciais = [r for r in g if r["alvo_us"] == 0]
            alvos = sorted({r["alvo_us"] for r in g})
            esperas = [decompor(r["esperas"]) for r in iniciais]
            fim = [r for r in g if r["alvo_us"] == alvos[-1]]
            print(mib, atraso, perfil, lado, "início ideal ms",
                  round(median(r["inicio_ideal_ns"] for r in fim)/1e6, 1),
                  "ms", [round(median(r["instante_ns"] for r in g if r["alvo_us"] == a)/1e6, 1) for a in alvos],
                  "f.get ms", [round(median(e[i][2] for e in esperas)/1e6, 1) for i in range(len(esperas[0]))])
        if unica:
            continue
        g = [r for r in pares if caso(r)]
        print("N-P ms", [round(median(r["ganho_ns"] for r in g if r["alvo_us"] == a)/1e6, 1) for a in alvos],
              "fim P-N", median(r["delta_gets_fim"] for r in g), "GETs",
              median(r["delta_bytes_fim"] for r in g), "bytes")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("Uso: analise.py prioridade.csv [CSV_NOVO_PARES] ou analise.py unica.csv")
    linhas = conferir(Path(sys.argv[1]))
    pares = [] if linhas[0]["lado"] == "U" else parear(linhas)
    resumir(linhas, pares)
    if len(sys.argv) == 3:
        assert pares
        with Path(sys.argv[2]).open("x", newline="", encoding="ascii") as arq:
            gravar = csv.DictWriter(arq, fieldnames=tuple(pares[0]), lineterminator="\n")
            gravar.writeheader()
            gravar.writerows(pares)
