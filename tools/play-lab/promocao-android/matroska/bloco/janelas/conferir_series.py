"""Compara as amostras com o ensaio de tamanhos e reconstrói os pares a partir dos CSVs."""
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median
import sys

from analise import conferir, pares


def ler(p):
    with p.open(encoding="ascii", newline="") as arquivo:
        return list(csv.DictReader(arquivo))


def verificar(pasta, outra):
    mkv = conferir(pasta / "mkv.csv")
    controles = conferir(pasta / "controles.csv")
    janelas = conferir(pasta / "janelas.csv")
    p = list(pares(janelas))
    assert ler(pasta / "pares.csv") == [{k: str(v) for k, v in r.items()} for r in p]
    for midia in ("regular", "alta"):
        referencia = ler(outra / f"{midia}.csv")
        inicio = [r for r in referencia if r["alvo_us"] == "0"]
        fim = [r for r in referencia if r["alvo_us"] == "1500000"]
        assert inicio and len(inicio) == len(fim)
        for m in mkv:
            if m["midia"] == midia:
                assert {r["sha256"] for r in inicio} == {m["primeira_sha256"]}
                assert {int(r["bytes"]) for r in inicio} == {m["primeira_bytes"]}
                for k in ("total", "cues", "cursor", "bytes", "sequencia", "audio_us", "video_us"):
                    assert {r[k] for r in fim} == {str(m[k])}, k
    hashes = defaultdict(set)
    for r in janelas + controles:
        if r["estado"] == "ok":
            hashes[r["trecho"], r["tamanho"]].add(r["sha256"])
    for r in ler(outra / "janelas.csv"):
        chave = r["caso"], int(r["tamanho"])
        if r["caso"] == "cauda" and chave in hashes:
            hashes[chave].add(r["sha256"])
    assert all(len(h) == 1 for h in hashes.values())
    print("Hashes coincidem nas caudas comuns, na primeira amostra e até 1,5 s de cada mídia")
    grupos = defaultdict(list)
    for r in p:
        if r["usou"]:
            grupos[r["modo"], r["perfil"], r["atraso_ms"], r["tamanho"]].append(r)
    for chave, g in sorted(grupos.items()):
        assert len(g) == 4 and sum(r["primeiro"] == "N" for r in g) == 2
        print(*chave, "ganhos medianos em ms (primeiro, fim, fim com prévio)",
              *(round(median(r[k] for r in g) / 1e6, 2) for k in
                ("ganho_primeiro_ns", "ganho_fim_ns", "ganho_com_previo_ns")),
              "custos medianos (GETs, bytes)", median(r["delta_gets"] for r in g),
              median(r["delta_bytes"] for r in g))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Uso: conferir_series.py DIRETORIO_JANELAS DIRETORIO_TAMANHOS")
    verificar(Path(sys.argv[1]), Path(sys.argv[2]))
