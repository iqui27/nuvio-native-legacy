#!/usr/bin/env python3
"""Gera uma única inicialização por trilha com o FFmpeg instalado localmente."""
from hashlib import sha256
from pathlib import Path
import argparse
import json
import shutil
import subprocess

CAIXAS = ("ftyp", "moov", "moof", "mdat")
FONTES = {
    "video": ["-i", "color=c=black:s=64x64:r=24:d=0.25", "-an", "-frames:v", "6",
              "-c:v", "libx264", "-pix_fmt", "yuv420p", "-preset", "ultrafast", "-g", "6"],
    "audio": ["-i", "anullsrc=r=48000:cl=stereo:d=0.25", "-vn", "-c:a", "aac", "-b:a", "96k"],
}


def inicio(dados):
    cursor = 0
    tamanhos = {}
    for nome in CAIXAS:
        tamanho = int.from_bytes(dados[cursor:cursor+4], "big")
        if tamanho < 8 or cursor + tamanho > len(dados) or dados[cursor+4:cursor+8] != nome.encode():
            raise ValueError("Estrutura inesperada ao ler " + nome)
        tamanhos[nome] = tamanho
        cursor += tamanho
    dados = dados[:tamanhos["ftyp"] + tamanhos["moov"]]
    if not (64 < len(dados) < 16384 and b"mvex" in dados):
        raise ValueError("Objeto de inicialização inválido")
    return dados, tamanhos


def gerar(destino):
    ff = shutil.which("ffmpeg")
    if not ff:
        raise RuntimeError("FFmpeg local ausente")
    versao = subprocess.check_output([ff, "-version"], text=True).splitlines()[0].split()[2]
    resumo = {"ffmpeg": versao, "trilhas": {}}
    destino.mkdir(mode=0o700)
    for nome, fonte in FONTES.items():
        args = [ff, "-nostdin", "-v", "error", "-threads", "1", "-filter_threads", "1",
                "-f", "lavfi", *fonte, "-threads", "1", "-map_metadata", "-1",
                "-movflags", "+empty_moov+frag_keyframe+default_base_moof", "-f", "mp4", "pipe:1"]
        dados = subprocess.check_output(args, timeout=20)
        init, tamanhos = inicio(dados)
        if (b"avc1" if nome == "video" else b"mp4a") not in init:
            raise ValueError("Formato da trilha não confere")
        (destino / (nome + ".init")).write_bytes(init)
        resumo["trilhas"][nome] = {"total": len(init), "sha256": sha256(init).hexdigest(),
                                    "caixas": tamanhos}
        print(nome, len(init), sha256(init).hexdigest())
    (destino / "init.json").write_text(json.dumps(resumo, indent=2, sort_keys=True) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pasta", type=Path)
    gerar(parser.parse_args().pasta)
