#!/usr/bin/env python3
"""Compara vídeo e áudio juntos após abrir as mesmas entradas em arquivo local."""

import argparse
from fractions import Fraction
import json
from pathlib import Path
import tempfile

from medir import ARQUIVOS
from preparar import FFMPEG, TAMANHO, executar, hash_dados

POSICOES = ("direto", "0", "10.5", "12.5")
JANELA = 30 * 48000


def grade(arquivo):
    info = json.loads(executar([
        "ffprobe", "-v", "error", "-show_packets", "-show_data_hash", "sha256",
        "-show_entries", "packet=pts,duration,stream_index,data_hash:"
        "packet_side_data=side_data_type,skip_samples,discard_padding:"
        "stream=index,codec_type,time_base", "-of", "json", str(arquivo)]))
    saida = {}
    for s in info["streams"]:
        fator = 48000 * Fraction(s["time_base"])
        trilha = [p for p in info["packets"] if p["stream_index"] == s["index"]]
        extra = [[i, int(d["skip_samples"]), int(d.get("discard_padding", 0))]
                 for i, p in enumerate(trilha) for d in p.get("side_data_list", []) if "skip_samples" in d]
        hashes = [bytes.fromhex(p["data_hash"].split(":")[1]) for p in trilha]
        desvios = []
        periodo = 1024 if s["codec_type"] == "audio" else 2000
        for n, (p, q) in enumerate(zip(trilha, trilha[1:])):
            intervalo = round((q["pts"] - p["pts"]) * fator)
            if intervalo != periodo:
                desvios.append([n, intervalo])
        saida[s["codec_type"]] = dict(pacotes=len(hashes), sha256=hash_dados(b"".join(hashes)),
                                      inicio=round(trilha[0]["pts"] * fator), descartes=extra,
                                      intervalos_atipicos=desvios)
    if set(saida) != {"audio", "video"}:
        raise ValueError("Falta uma trilha")
    return saida


def decodificar_av(arquivo, t):
    ponto = [] if t == "direto" else ["-ss", t]
    cmd = [*FFMPEG, *ponto, "-i", str(arquivo),
           "-map", "0:a:0", "-threads:a", "1", "-c:a", "pcm_s16le",
           "-map", "0:v:0", "-threads:v", "1", "-pix_fmt", "yuv420p",
           "-enc_time_base:v", "1:48000", "-fps_mode:v", "passthrough", "-c:v", "rawvideo",
           "-t", "30.15", "-f", "framehash", "-hash", "sha256", "-"]
    texto = executar(cmd).decode()
    for marca in ("#tb 0: 1/48000", "#tb 1: 1/48000", "#codec_id 0: pcm_s16le",
                  "#channel_layout_name 0: stereo", "#codec_id 1: rawvideo", "#dimensions 1: 3840x2160"):
        if marca not in texto:
            raise ValueError(f"Faltou o marcador {marca}")
    trilhas = [[], []]
    for l in texto.splitlines():
        if not l or l.startswith("#"):
            continue
        i, dts, pts, dur, n, h = (x.strip() for x in l.split(",")[:6])
        i, dts, pts, dur, n = map(int, (i, dts, pts, dur, n))
        if dts != pts or n != (TAMANHO if i else 4 * dur) or dur <= 0:
            raise ValueError(f"Saída inesperada em {l}")
        trilhas[i].append((pts, dur, bytes.fromhex(h)))
    return trilhas


def resumir(blocos, video):
    inicio = blocos[0][0]
    fim = inicio + JANELA
    if blocos[-1][0] + blocos[-1][1] < fim:
        raise ValueError("Saída curta antes do fim da janela")
    faixa = [(t, dur, h) for t, dur, h in blocos if t < fim]
    lacunas = []
    atipicos = []
    fim_anterior = inicio
    soma = 0
    completos = []
    for n, (t, dur, h) in enumerate(faixa):
        if t != fim_anterior:
            lacunas.append([n, fim_anterior - inicio, t - fim_anterior])
        if dur != (2000 if video else 1024):
            atipicos.append([n, dur])
        fim_anterior = t + dur
        soma += min(fim, fim_anterior) - t
        if fim_anterior <= fim:
            completos.append(h)
    return dict(inicio=inicio, blocos=len(faixa), unidades=soma, lacunas=lacunas,
                duracoes_atipicas=atipicos, primeiro=faixa[0][2].hex(), completos=len(completos),
                sha256=hash_dados(b"".join(completos)))


def alternativa(fonte, pasta):
    for seg in (2, 6):
        dest = pasta / str(seg)
        dest.mkdir()
        executar([*FFMPEG, "-i", str(fonte), "-map", "0:v", "-map", "0:a", "-c", "copy",
                  "-f", "dash", "-dash_segment_type", "mp4", "-seg_duration", str(seg),
                  "-use_timeline", "1", "-use_template", "1", "-hls_playlist", "1",
                  "-adaptation_sets", "id=0,streams=v id=1,streams=a",
                  "-format_options", "use_editlist=0", str(dest / "principal.mpd")])


def ensaiar(raiz, saida, sem_lista):
    for via, arquivo in ARQUIVOS.items():
        if sem_lista and via == "mp4":
            continue
        fonte = raiz / arquivo
        pacotes = grade(fonte)
        for pos in (("direto",) if sem_lista else POSICOES):
            som, imagem = decodificar_av(fonte, pos)
            a, v = resumir(som, False), resumir(imagem, True)
            r = dict(variante="sem_lista" if sem_lista else "padrao", via=via, posicao=pos,
                     entrada=pacotes, audio=a, video=v)
            saida.write(json.dumps(r, ensure_ascii=False, separators=(",", ":")) + "\n")
            saida.flush()
            print(r["variante"], via, pos, v["blocos"], len(a["lacunas"]), a["unidades"], flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("filme", type=Path)
    p.add_argument("saida", type=Path)
    a = p.parse_args()
    raiz = a.filme.resolve()
    with a.saida.open("x", encoding="utf-8") as saida:
        ensaiar(raiz, saida, False)
        with tempfile.TemporaryDirectory(dir=a.saida.parent) as d:
            pasta = Path(d).resolve()
            alternativa(raiz / "filme.mp4", pasta)
            ensaiar(pasta, saida, True)


if __name__ == "__main__":
    main()
