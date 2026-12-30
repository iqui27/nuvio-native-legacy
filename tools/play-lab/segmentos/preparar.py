#!/usr/bin/env python3
"""Gera um único filme sintético e dois conjuntos compartilhados por HLS e DASH."""

import argparse
import hashlib
import json
import re
import subprocess
from pathlib import Path

TAMANHO = 3840 * 2160 * 3 // 2
TEMPOS = ("0", "10.5", "12.5")
DURACAO = 48
FFMPEG = ["ffmpeg", "-v", "error", "-nostdin", "-filter_threads", "1", "-threads", "1"]


def executar(cmd):
    return subprocess.run(cmd, stdout=subprocess.PIPE, check=True, timeout=480).stdout


def hash_dados(dados):
    return hashlib.sha256(dados).hexdigest()


def decodificar(fonte, posicao):
    return [*FFMPEG, "-ss", posicao, "-i", str(fonte), "-map", "0:v:0", "-an",
            "-threads", "1", "-frames:v", "1", "-pix_fmt", "yuv420p", "-f", "rawvideo", "-"]


def resumo(nome):
    # Normalizar pelo primeiro PTS só na comparação dos intervalos. Registrar
    # em separado o PTS bruto de início e o hash de todos os pacotes em ordem.
    info = json.loads(executar([
        "ffprobe", "-v", "error", "-show_packets", "-show_data_hash", "sha256",
        "-show_entries", "packet=stream_index,pts_time,size,data_hash,flags:"
        "stream=index,codec_type,codec_name,width,height,sample_rate,channels",
        "-of", "json", str(nome)]))
    faixas = {}
    for s in info["streams"]:
        lista = [p for p in info["packets"] if p["stream_index"] == s["index"]]
        hashes = [bytes.fromhex(p["data_hash"].split(":")[1]) for p in lista]
        tempos = [round(float(p["pts_time"]) * 1_000_000) for p in lista]
        tipo = s["codec_type"]
        if tipo in faixas or not lista:
            raise ValueError(f"Trilha inválida em {nome}")
        faixas[tipo] = dict(
            formato={k: v for k, v in s.items() if k != "index"},
            pacotes=len(lista), bytes=sum(int(p["size"]) for p in lista),
            sha256=hash_dados(b"".join(hashes)), inicio_us=tempos[0],
            saltos_us=[t - tempos[0] for p, t in zip(lista, tempos)
                       if tipo == "video" and "K" in p["flags"]])
        if any(b <= a for a, b in zip(tempos, tempos[1:])):
            raise ValueError(f"Tempo fora de ordem em {nome}")
        if tipo == "video" and (s["codec_name"], s["width"], s["height"]) != ("h264", 3840, 2160):
            raise ValueError("Vídeo não corresponde ao perfil")
        if tipo == "audio" and (s["codec_name"], s["channels"], s["sample_rate"]) != ("aac", 2, "48000"):
            raise ValueError("Áudio não corresponde ao perfil")
        periodo = 1_000_000 / 24 if tipo == "video" else 1024_000_000 / 48000
        if any(abs(t - tempos[0] - n * periodo) > 2 for n, t in enumerate(tempos)):
            raise ValueError(f"Cadência irregular em {nome}")
    if set(faixas) != {"audio", "video"}:
        raise ValueError("Esperadas duas trilhas")
    return faixas


def conferir_quadros(fonte):
    # Verificação independente, percorrendo o vídeo do início sem busca.
    indices = [int(float(t) * 24) for t in TEMPOS]
    selecionar = "select=" + "+".join(f"eq(n\\,{n})" for n in indices)
    tabela = executar([*FFMPEG, "-i", str(fonte), "-an", "-vf", selecionar, "-fps_mode", "passthrough",
                       "-threads", "1", "-frames:v", str(len(indices)), "-pix_fmt", "yuv420p",
                       "-f", "framehash", "-hash", "sha256", "-"]).decode()
    if "#tb 0: 1/24" not in tabela:
        raise ValueError("Base de tempo incorreta")
    linhas = [x.split(",") for x in tabela.splitlines() if x and not x.startswith("#")]
    if [int(x[2]) for x in linhas] != indices or any(int(x[-2]) != TAMANHO for x in linhas):
        raise ValueError("PTS ou tamanho de quadro divergentes")
    return {t: x[-1].strip() for t, x in zip(TEMPOS, linhas)}


def gerar(fonte, duracao):
    # Um padrão em movimento e um tom de teste de baixa amplitude. Sem dados de terceiros.
    executar([*FFMPEG, "-f", "lavfi", "-i", f"testsrc2=size=3840x2160:rate=24:duration={duracao}",
              "-f", "lavfi", "-i", f"sine=frequency=713:sample_rate=48000:duration={duracao}",
              "-map", "0:v", "-map", "1:a", "-c:v", "libx264", "-threads", "1",
              "-preset", "ultrafast", "-pix_fmt", "yuv420p", "-g", "48", "-sc_threshold", "0",
              "-bf", "0", "-crf", "25", "-maxrate", "14M", "-bufsize", "14M",
              "-c:a", "aac", "-ar", "48000", "-ac", "2", "-b:a", "128k",
              "-movflags", "+faststart", str(fonte)])


def empacotar(fonte, alvo, dur):
    alvo.mkdir()
    mpd = alvo / "principal.mpd"
    executar([*FFMPEG, "-i", str(fonte), "-map", "0:v", "-map", "0:a", "-c", "copy",
              "-f", "dash", "-dash_segment_type", "mp4", "-seg_duration", str(dur),
              "-use_timeline", "1", "-use_template", "1", "-hls_playlist", "1",
              "-adaptation_sets", "id=0,streams=v id=1,streams=a", str(mpd)])
    return mpd


def preparar(pasta):
    pasta.mkdir(exist_ok=False)
    fonte = pasta / "filme.mp4"
    gerar(fonte, DURACAO)
    base = resumo(fonte)
    if base["video"]["saltos_us"] != list(range(0, DURACAO * 1_000_000, 2_000_000)):
        raise ValueError("Amostras de acesso aleatório fora da grade de 2 s")
    prova = {"ffmpeg": executar(["ffmpeg", "-version"]).decode().splitlines()[0],
             "mp4": base, "quadros": {}, "formatos": {}}
    for t in TEMPOS:
        quadro = executar(decodificar(fonte, t))
        if len(quadro) != TAMANHO:
            raise ValueError(f"Quadro incompleto em {t} s")
        prova["quadros"][t] = hash_dados(quadro)
    if prova["quadros"] != conferir_quadros(fonte):
        raise ValueError("A busca local não reproduziu o quadro exato")
    for dur in (2, 6):
        alvo = pasta / str(dur)
        mpd = empacotar(fonte, alvo, dur)
        prova["formatos"][str(dur)] = {}
        for i, tipo in enumerate(("video", "audio")):
            texto = (alvo / f"media_{i}.m3u8").read_text()
            partes = [x for x in texto.splitlines() if x and not x.startswith("#")]
            limites = [float(t) for t in re.findall(r"^#EXTINF:([.0-9]+)", texto, re.M)]
            if not partes or len(partes) != len(limites) or "#EXT-X-ENDLIST" not in texto:
                raise ValueError("Playlist de mídia incompleta")
            if tipo == "video" and limites != [float(dur)] * (DURACAO // dur):
                raise ValueError("Vídeo segmentado fora dos limites previstos")
            if any(not (alvo / parte).is_file() for parte in partes):
                raise ValueError("Faltam fragmentos")
            prova["formatos"][str(dur)][tipo] = {"partes": len(partes), "duracoes": limites,
                                                  "bytes_primeira": (alvo / partes[0]).stat().st_size}
        # A mesma representação já empacotada deve resultar nos mesmos pacotes
        # se for aberta a partir do índice de qualquer um dos dois protocolos.
        for manifesto in [mpd, alvo / "master.m3u8"]:
            dados = resumo(manifesto)
            prova["formatos"][str(dur)][manifesto.suffix] = dados
            if dados != base:
                (pasta / "divergencia.json").write_text(json.dumps({"base": base, "dados": dados}, indent=2))
                raise ValueError(f"Pacotes divergentes em {manifesto}")
    print(json.dumps(prova, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pasta", type=Path, help="Diretório novo para os vídeos temporários")
    preparar(p.parse_args().pasta.resolve())
