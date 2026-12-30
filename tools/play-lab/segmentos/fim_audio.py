#!/usr/bin/env python3
"""Separa os pacotes entregues na leitura conjunta dos entregues ao selecionar só áudio."""

import argparse
import csv
import json
from pathlib import Path
import tempfile

from preparar import empacotar, executar, gerar, hash_dados


def pacotes(entrada, somente_audio):
    opcoes = ["-select_streams", "a"] if somente_audio else []
    dados = json.loads(executar([
        "ffprobe", "-v", "error", *opcoes, "-show_packets", "-show_data_hash", "sha256",
        "-show_entries", "packet=pts_time,size,data_hash,stream_index:stream=index,codec_type",
        "-of", "json", str(entrada)]))
    audio, = (s["index"] for s in dados["streams"] if s["codec_type"] == "audio")
    return [(round(float(p["pts_time"]) * 1_000_000), int(p["size"]),
             bytes.fromhex(p["data_hash"].split(":")[1]))
            for p in dados["packets"] if p["stream_index"] == audio]


def linha(dur, nome, modo, itens, referencia):
    comuns = 0
    for a, b in zip(itens, referencia):
        if a != b:
            break
        comuns += 1
    return dict(duracao_s=dur, via=nome, leitura=modo, pacotes=len(itens),
                bytes=sum(n for _, n, _ in itens),
                sha256=hash_dados(b"".join(h for _, _, h in itens)),
                inicio_us=itens[0][0], ultimo_us=itens[-1][0], ultimo_bytes=itens[-1][1],
                prefixo_igual=comuns, ausentes_final=max(0, len(referencia) - comuns))


def amostrar(pasta, dur, pronta=False):
    pasta = pasta.resolve()
    fonte = pasta / "filme.mp4"
    if not pronta:
        pasta.mkdir()
        gerar(fonte, dur)
        for seg in (2, 6):
            empacotar(fonte, pasta / str(seg), seg)
    entradas = {"mp4": fonte}
    for seg in (2, 6):
        entradas[f"hls{seg}"] = pasta / str(seg) / "master.m3u8"
        entradas[f"dash{seg}"] = pasta / str(seg) / "principal.mpd"
    referencia = pacotes(fonte, True)
    for nome, entrada in entradas.items():
        for modo in ("conjunta", "audio"):
            itens = pacotes(entrada, modo == "audio")
            yield linha(dur, nome, modo, itens, referencia)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("saida", type=Path)
    p.add_argument("--reusar-48", type=Path, help="Pasta do filme de 48 s gerado por preparar.py")
    args = p.parse_args()
    with tempfile.TemporaryDirectory(dir=args.saida.parent) as pasta:
        linhas = []
        for dur in (24, 36, 48):
            pronta = dur == 48 and args.reusar_48 is not None
            fonte = args.reusar_48 if pronta else Path(pasta) / str(dur)
            linhas.extend(amostrar(fonte, dur, pronta))
    with args.saida.open("x", newline="") as f:
        w = csv.DictWriter(f, list(linhas[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(linhas)


if __name__ == "__main__":
    main()
