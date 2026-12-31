#!/usr/bin/env python3
"""Sincroniza gravações curtas do screenrecord com um único OK da TCL.

Uso: python3 -B winscope.py captura.mp4 captura.ab > captura.csv
O CSV começa no quadro zero. Tempos negativos antecedem o registro da tecla.
Os indicadores da imagem composta ajudam a localizar a cena para inspeção.
Não medem a saída física do painel nem identificam o filme automaticamente.
"""
import csv
import mmap
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

LEGADO = b"#VV1NSC0PET1ME!#"
ATUAL = b"#VV1NSC0PET1ME2#"
MS = 1_000_000
TOLERANCIA = 3 * MS
TAMANHO = 96 * 54 * 3
COLUNAS = ("quadro", "ms", "luz", "branco", "ciano", "diferenca")


class Falha(ValueError):
    """Somente mensagens fixas, sem dados de entrada."""


def posicao(dados, assinatura):
    i = dados.find(assinatura)
    if i < 0 or dados.find(assinatura, i + 1) >= 0:
        raise Falha("Assinatura Winscope ausente ou repetida.")
    return i + len(assinatura)


def metadados(dados):
    # AOSP frameworks/av/cmds/screenrecord/screenrecord.cpp, writeWinscopeMetadata.
    # A implementação escreve framesCount como uint32 nos dois formatos.
    a, b = posicao(dados, LEGADO), posicao(dados, ATUAL)
    try:
        n1, = struct.unpack_from("<I", dados, a)
        versao, desvio, n2 = struct.unpack_from("<IqI", dados, b)
        if versao != 2:
            raise Falha("Versão Winscope incompatível.")
        if not n1 or n1 != n2 or n1 > 8192:  # Limita o RGB decodificado a cerca de 122 MiB.
            raise Falha("Contagem Winscope inválida, divergente ou acima de 8192 quadros.")
        v1 = struct.unpack_from(f"<{n1}Q", dados, a + 4)
        v2 = struct.unpack_from(f"<{n2}Q", dados, b + 16)
    except struct.error:
        raise Falha("Metadados Winscope truncados.") from None
    if any(abs(us * 1000 - ns) >= TOLERANCIA for us, ns in zip(v1, v2)):
        raise Falha("Relógios Winscope legado e atual divergentes.")
    if any(x >= y for x, y in zip(v2, v2[1:])):
        raise Falha("Ordem temporal dos quadros inválida.")
    return desvio, v2


def sincronizar(dados, linhas):
    desvio, instantes = metadados(dados)
    relogios, teclas = [], []
    for linha in linhas:
        linha = linha.strip()
        if linha.startswith("SF clock "):
            m = re.fullmatch(r"SF clock ([0-9]{13}) ([0-9]{1,13})", linha)
            if not m or abs((int(m[1]) - int(m[2])) * MS - desvio) >= TOLERANCIA:
                raise Falha("SF clock inválido ou divergente do Winscope.")
            relogios.append(int(m[1]))
        elif " key DPAD_CENTER" in linha or " key ENTER" in linha:
            m = re.fullmatch(r"([0-9]{10})\.([0-9]{3}) key DPAD_CENTER(?: eventTime=[0-9]+)?", linha)
            if not m:
                raise Falha("Registro de OK inválido ou ambíguo.")
            # logcat -v epoch marca o atendimento da tecla. eventTime usa outra base.
            teclas.append(int(m[1] + m[2]))
    if len(teclas) != 1:
        raise Falha("Esperado um único DPAD_CENTER.")
    clique = teclas[0]
    if len(relogios) != 2 or not relogios[0] <= clique <= relogios[1]:
        raise Falha("Faltam leituras SF clock antes e depois do OK.")
    tempos = [ns + desvio - clique * MS for ns in instantes]
    if not tempos[0] < 0 <= tempos[-1]:
        raise Falha("O OK está fora da gravação.")
    return [round(t / MS) for t in tempos]


def decodificar(arquivo, n):
    cmd = [
        "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-threads", "1",
        "-protocol_whitelist", "file", "-f", "mov", "-i", str(arquivo.absolute()),
        "-map", "0:v:0", "-filter_threads", "1", "-vf",
        "scale=96:54:flags=area,settb=1/60,setpts=N", "-pix_fmt", "rgb24",
        "-threads", "1", "-enc_time_base", "1/60", "-fps_mode", "passthrough",
        "-frames:v", str(n + 1), "-f", "rawvideo", "-",
    ]
    try:
        return subprocess.run(
            cmd, check=True, timeout=120, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
            env={k: v for k, v in os.environ.items() if k != "FFREPORT"},
        ).stdout
    except (OSError, subprocess.SubprocessError):
        raise Falha("Falha do FFmpeg. Confira a instalação e o MP4 local.") from None


def medidas(tempos, video):
    if len(video) != len(tempos) * TAMANHO:
        raise Falha("Contagem de quadros decodificados difere do Winscope.")
    anterior = None
    for i, ms in enumerate(tempos):
        p = i * TAMANHO
        centro = video[p + 9 * 96 * 3:p + 46 * 96 * 3]
        pixels = list(zip(centro[::3], centro[1::3], centro[2::3]))
        luz = round(sum(centro) / len(pixels) / 3)
        branco = round(sum(min(rgb) >= 190 for rgb in pixels) * 100 / len(pixels))
        ciano = round(sum(r < 80 and g > 120 and b > 150 for r, g, b in pixels) * 100 / len(pixels))
        diferenca = 0 if anterior is None else sum(
            abs(a - b) for a, b in zip(centro, anterior)) // len(centro)
        yield i, ms, luz, branco, ciano, diferenca
        anterior = centro


def main(args):
    if args in (["--help"], ["-h"]):
        print(__doc__)
        return 0
    if len(args) != 2:
        print("Uso: python3 -B winscope.py captura.mp4 captura.ab", file=sys.stderr)
        return 2
    try:
        video, registro = map(Path, args)
        with video.open("rb") as f, registro.open(encoding="utf-8") as linhas:
            with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as dados:
                tempos = sincronizar(dados, linhas)
        linhas_csv = list(medidas(tempos, decodificar(video, len(tempos))))
    except Falha as erro:
        print(erro, file=sys.stderr)
        return 1
    except (ValueError, OSError, OverflowError):
        print("Confira os arquivos locais da captura e do registro.", file=sys.stderr)
        return 1
    saida = csv.writer(sys.stdout, lineterminator="\n")
    saida.writerow(COLUNAS)
    saida.writerows(linhas_csv)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
