#!/usr/bin/env python3
"""Meça o backend MPV do aplicativo no macOS com vídeo local e janela oculta."""
import argparse
import json
import os
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import threading

from startup import LocalServer, Origin, ffmpeg

ROOT = Path(__file__).resolve().parents[2]


def preparar(pasta):
    exe = pasta / "render"
    prefixo = Path(os.environ.get("NUVIO_DESKTOP_PREFIX", "/opt/homebrew"))
    subprocess.run([
        "cc", "-std=gnu11", "-O1", "-DNV_DESKTOP_MPV", "-DNV_MPV_TEST",
        "-Wno-deprecated-declarations", "-Isrc", "tools/play-lab/render_mpv.c",
        "src/video_mpv.c", "src/video.c", "src/video_modo.c",
        "-I" + str(prefixo / "include"), "-L" + str(prefixo / "lib"),
        "-lSDL2", "-framework", "OpenGL", "-lmpv", "-o", str(exe),
    ], cwd=ROOT, check=True, timeout=90)
    original, rapido = pasta / "original.mp4", pasta / "faststart.mp4"
    # As duas cores distinguem uma retomada correta de um quadro do início.
    cores = ("drawbox=x=440:y=260:w=400:h=200:color=red:t=fill,"
             "drawbox=x=440:y=260:w=400:h=200:color=blue:t=fill:enable='gte(t,10)'")
    ffmpeg("-f", "lavfi", "-i", "testsrc2=size=1280x720:rate=24:duration=18",
           "-vf", cores, "-c:v", "libx264", "-preset", "ultrafast", "-threads", "2",
           "-crf", "28", "-g", "24", "-an", "-pix_fmt", "yuv420p", original).check_returncode()
    ffmpeg("-i", original, "-c", "copy", "-movflags", "+faststart", rapido).check_returncode()
    clips = {p.stem: p.read_bytes() for p in (original, rapido)}
    for nome, dados in clips.items():
        if (dados.index(b"moov") < dados.index(b"mdat")) != (nome == "faststart"):
            raise RuntimeError("ordem dos blocos MP4 inesperada")
    return exe, clips


def medir(exe, dados, alvo, atraso):
    env = {k: v for k, v in os.environ.items() if not k.lower().endswith("_proxy")}
    env.pop("NUVIO_MPV_LOG", None)
    env["HOME"] = str(exe.parent)
    with LocalServer(("127.0.0.1", 0), Origin) as servidor:
        servidor.requests, servidor.clip = [], dados
        servidor.ranges, servidor.delay_ms = True, atraso
        fio = threading.Thread(target=servidor.serve_forever, args=(0.01,), daemon=True)
        fio.start()
        try:
            r = subprocess.run([exe, str(servidor.server_port), str(alvo)],
                               env=env, stdout=subprocess.PIPE, text=True, timeout=25, check=True)
        finally:
            servidor.shutdown()
            fio.join()
    linhas = [l for l in r.stdout.splitlines() if l.startswith("mpv_bancada ")]
    if len(linhas) != 1 or not servidor.requests:
        raise RuntimeError("leitura HTTP ou medição do player ausente")
    pixels, troca, tocando = map(int, linhas[0].split()[1:])
    if not 0 <= pixels <= troca <= tocando:
        raise RuntimeError("eventos fora de ordem")
    return {"pixels_ms": pixels, "swap_ms": troca, "tocando_ms": tocando,
            "http": [a["status"] for a in servidor.requests],
            "bytes_servidos": sum(a["sent"] for a in servidor.requests)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runs", type=int, choices=range(1, 11), default=3)
    parser.add_argument("--delay-ms", type=int, choices=range(501), default=20, metavar="0-500")
    args = parser.parse_args()
    if sys.platform != "darwin":
        parser.error("este ensaio requer macOS e um contexto OpenGL")
    casos = []
    with tempfile.TemporaryDirectory(prefix="nuvio-mpv-http-") as temp:
        exe, clips = preparar(Path(temp))
        for alvo in (0, 12):
            amostras = {n: [] for n in clips}
            for i in range(args.runs):
                for nome in (clips if i % 2 == 0 else reversed(clips)):
                    amostras[nome].append(medir(exe, clips[nome], alvo, args.delay_ms))
            for nome, grupo in amostras.items():
                casos.append({"posicao_s": alvo, "mp4": nome, "amostras": grupo,
                              "mediana_pixels_ms": statistics.median(p["pixels_ms"] for p in grupo)})
    print(json.dumps({"atraso_ms": args.delay_ms, "casos": casos}, indent=2))


if __name__ == "__main__":
    main()
