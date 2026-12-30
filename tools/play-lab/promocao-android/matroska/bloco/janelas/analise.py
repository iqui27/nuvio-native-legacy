"""Confere cada sessão, inclusive controles negativos e as aberturas reais do extrator."""
from collections import Counter, defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from serie import CAMPOS, EXTRATOR, M, controles, elegivel, extrator, regulares

TEXTO = {"lado", "ordem", "trecho", "perfil", "tipo", "estado", "erro", "sha256", "faixas",
         "midia", "pedidos", "conhecidos", "primeira_sha256", "sequencia"}


def faixas(r):
    pedidos = [tuple(map(int, p.split("-"))) for p in r["faixas"].split("_")]
    assert len(pedidos) == r["gets"] and sum(p[-1] for p in pedidos) == r["escritos"]
    assert [p[3] for p in pedidos] == sorted(p[3] for p in pedidos)
    for i, f, z, t, s, u, b in pedidos:
        assert i <= f and z < r["total"] and (r.get("tipo") == "sem_range" or i <= z <= f)
        assert t > 0 and ((u == 0 and b == 0) or (u >= s >= t + r.get("atraso_ms", 25)*10**6 and b > 0))
        if r.get("teto_individual_bytes_s") and b:
            assert b*10**9 <= (u-s)*r["teto_individual_bytes_s"]
    assert 0 < r["pico"] <= 4 and r["vagas"] == 4 and r["abertos"] == r["encerrados"]
    return pedidos


def validar_extrator(linhas):
    assert [(r["midia"], r["lado"]) for r in linhas] == list(extrator())
    for r in linhas:
        p = faixas(r)
        assert r["pedidos"] == "-1_-1_-1"
        assert r["conhecidos"] == f"-1_{r['total']}_{r['total']}"
        assert r["usou"] == r["ampliou"] == 0
        assert [i[0] for i in p[:3]] == [0, r["cues"], r["cursor"]]
        assert p[1][1] == p[1][2] == r["total"] - 1
        assert r["abertos"] == 3 and min(r["video_us"], r["audio_us"]) >= 1_500_000
        assert 0 < r["primeira_ns"] < r["fim_ns"]
        assert r["gets_primeira"] == sum(f[3] <= r["primeira_ns"] for f in p)
        assert r["gets_ultimo"] == sum(f[3] <= r["fim_ns"] for f in p)
        assert len(r["primeira_sha256"]) == len(r["sequencia"]) == 64
    for midia in ("regular", "alta"):
        g = [r for r in linhas if r["midia"] == midia]
        for k in ("total", "cues", "cursor", "primeira_bytes", "primeira_sha256", "sequencia",
                  "bytes", "video_us", "audio_us"):
            assert len({r[k] for r in g}) == 1, k
        print(midia, "Cues", g[0]["total"] - g[0]["cues"], "bytes, 3 DataSpecs sem limite por sessão")


def validar(r):
    n, tipo = r["tamanho"], r["tipo"]
    cauda = r["trecho"] == "cauda"
    h = r["lado"] != "N"
    previo = tipo not in ("legado", "desconhecido")
    pos = r["total"] - n if cauda else 20_000_023
    assert r["inicio"] == pos
    assert r["pedido"] == (-1 if tipo in ("aberta", "legado") else n)
    assert r["conhecido"] == (r["total"] if previo else -1)
    assert r["gets_previos"] == r["bytes_previos"] == int(previo)
    assert (r["tempo_previo_ns"] > 0) == previo
    assert r["teto_individual_bytes_s"] == (2*M if r["perfil"] == "limitada" else 0)
    assert r["ativos"] == 0 and r["bytes"] == r["bytes_eventos"]
    assert r["abriu_ns"] <= r["fim_ns"] <= r["fechou_ns"] <= r["encerrou_ns"]
    if r["bytes"]:
        assert 0 < r["abriu_ns"] <= r["primeiro_ns"] <= r["fim_ns"]
    p = faixas(r)
    assert p[0][0] == pos
    assert sum(f[3] <= r["fim_ns"] for f in p) == r["gets_ate_fim"]
    assert r["escritos_ate_fim"] <= r["escritos"]
    assert len(r["sha256"]) == 64 and int(r["sha256"], 16) >= 0
    candidata = h and previo and tipo not in ("mutavel", "com_chave") and r["pedido"] > 0 and elegivel(r["trecho"], n)
    assert r["ampliou"] == int(candidata and not cauda)
    usa = candidata and tipo not in ("curta", "curtas", "sem_range", "versao", "tamanho", "offset")
    assert r["usou"] == int(usa)
    if tipo == "legado":
        assert r["total"] == {2497: 5_490_455_272, 204800: 24_891_962_527, 612132: 54_212_259_960}[n]
        assert p[0][1] == pos + M - 1
    else:
        assert p[0][1] == pos + (n if r["ampliou"] else min(n, M)) - 1
    if tipo != "sem_range":
        assert all(i >= pos and z < pos+n for i, f, z, *_ in p)
    if tipo in ("curta", "curtas"):
        assert p[0][2] == pos+77_464
    if tipo in ("curtas", "truncada", "tamanho", "offset", "sem_range") or (tipo == "versao" and h):
        assert r["estado"] == "rejeitado" and r["bytes"] < n and r["erro"] != "nenhum"
        if tipo == "truncada":
            assert r["bytes"] <= 77_465
        return
    if tipo == "cancelar":
        assert r["estado"] == "cancelado" and r["bytes"] == 65_536 and r["erro"] == "Cancelamento"
    elif tipo == "sem_consumo":
        assert r["estado"] == "abandonado" and r["bytes"] == 0
    else:
        assert r["estado"] == "ok" and r["bytes"] == n and r["erro"] == "nenhum"
    assert r["abertos"] == 1
    if usa:
        assert len(p) == 1 and r["contatos"] == 0
        assert p[0][1] == p[0][2] == pos+n-1
    elif not cauda:
        assert len(p) == (1 if n <= M else 2)
        assert r["contatos"] == 0 and p[-1][:3] == (pos, pos+n-1, pos+n-1)
    elif tipo not in ("sem_consumo", "cancelar"):
        assert len(p) == (1 if n <= M//4 else 3 if n == M//4+1 else 4)
        assert r["contatos"] == len(p)-1
        if n == 612_132 and tipo != "curta":
            assert sorted((f[0]-pos, f[1]-pos) for f in p[1:]) == [
                (153033, 306065), (306066, 459098), (459099, 612131)]


def conferir(caminho):
    with caminho.open("r", encoding="ascii", newline="") as arq:
        tabela = csv.DictReader(arq)
        assert tabela.fieldnames in (CAMPOS, EXTRATOR)
        linhas = [{k: v if k in TEXTO else int(v) for k, v in r.items()} for r in tabela]
    if "midia" in linhas[0]:
        validar_extrator(linhas)
        return linhas
    plano = regulares if linhas[0]["tipo"] == "normal" else controles
    assert [tuple(r[k] for k in CAMPOS[:9]) for r in linhas] == list(plano())
    hashes = defaultdict(set)
    for r in linhas:
        validar(r)
        if r["estado"] == "ok":
            hashes[r["trecho"], r["tamanho"]].add(r["sha256"])
    assert all(len(h) == 1 for h in hashes.values())
    print(len(linhas), "sessões", Counter(r["estado"] for r in linhas))
    return linhas


def pares(linhas):
    grupos = defaultdict(dict)
    for r in linhas:
        chave = r["trecho"], r["tamanho"], r["atraso_ms"], r["perfil"], r["rodada"], (r["posicao"]+1)//2
        grupos[chave][r["lado"]] = r
    for (trecho, n, atraso, perfil, rodada, par), lados in grupos.items():
        a = lados["N"]
        h = "H1" if trecho == "cauda" else "H2"
        b = lados[h]
        assert abs(a["posicao"]-b["posicao"]) == 1 and a["sha256"] == b["sha256"]
        yield dict(trecho=trecho, tamanho=n, atraso_ms=atraso, perfil=perfil, rodada=rodada,
                   par=par, modo=h, primeiro="N" if a["posicao"] < b["posicao"] else h,
                   usou=b["usou"], ganho_abriu_ns=a["abriu_ns"]-b["abriu_ns"],
                   ganho_primeiro_ns=a["primeiro_ns"]-b["primeiro_ns"], ganho_fim_ns=a["fim_ns"]-b["fim_ns"],
                   ganho_com_previo_ns=a["fim_ns"]+a["tempo_previo_ns"]-b["fim_ns"]-b["tempo_previo_ns"],
                   delta_gets=b["gets"]-a["gets"], delta_bytes=b["escritos"]-a["escritos"])


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("Uso: analise.py captura.csv [PARES_NOVOS]")
    linhas = conferir(Path(sys.argv[1]))
    if linhas[0].get("tipo") == "normal":
        p = list(pares(linhas))
        if len(sys.argv) == 3:
            with Path(sys.argv[2]).open("x", encoding="ascii", newline="") as arq:
                w = csv.DictWriter(arq, fieldnames=tuple(p[0]), lineterminator="\n")
                w.writeheader()
                w.writerows(p)
        for h in ("H1", "H2"):
            for perfil in ("normal", "limitada"):
                for atraso in (25, 350):
                    g = [r for r in p if r["modo"] == h and r["usou"] and r["perfil"] == perfil
                         and r["atraso_ms"] == atraso]
                    print(h, perfil, atraso, len(g), "pares elegíveis, ganho mediano em ms",
                          round(median(r["ganho_fim_ns"] for r in g)/1e6, 2))
