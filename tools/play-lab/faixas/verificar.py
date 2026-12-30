#!/usr/bin/env python3
"""Prova que as mídias foram apenas reordenadas e identifica cada faixa por conteúdo."""
from array import array
import csv
import hashlib
import json
import subprocess
import sys

from gerar import PASTA, SOM, TEXTO, ORDEM, ffmpeg

TAXA = 48_000


def exigir(condicao, motivo):
    if not condicao:
        raise ValueError(motivo)


def ler(caminho):
    saida = subprocess.check_output([
        "nice", "-n", "19", "ffprobe", "-v", "error", "-threads", "1",
        "-protocol_whitelist", "file", "-show_packets", "-show_data_hash", "sha256",
        "-show_entries", "stream=index,codec_type,codec_name,channels,channel_layout,sample_rate,"
        "width,height,r_frame_rate,time_base:stream_tags=language,title:stream_disposition=forced,hearing_impaired:"
        "packet=stream_index,pts,dts,duration,size,flags,data_hash", "-of", "json", str(caminho)
    ], timeout=30)
    return json.loads(saida)


def pcm(caminho, ordinal, canais, hz, inicio):
    dados = ffmpeg("-protocol_whitelist", "file", "-i", str(caminho), "-map", f"0:a:{ordinal}",
                   "-c:a", "pcm_s16le", "-threads:a", "1", "-f", "s16le", "pipe:1")
    amostras = array("h", dados)
    if sys.byteorder == "big":
        amostras.byteswap()
    exigir(len(amostras) == canais * TAXA * 4, "duração do áudio alterada")
    # Estimar uma frequência por canal durante 250 ms em torno de 1 e 3 s.
    # As janelas são relativas ao PTS do primeiro pacote, sem buscar pela ordem.
    for centro in (1000, 3000):
        inicio_janela = (centro - 125 - inicio) * TAXA // 1000
        for canal in range(canais):
            pos = inicio_janela * canais + canal
            bloco = amostras[pos:pos + TAXA // 4 * canais:canais]
            esperado = 64 if canal == 3 else hz + 40 * canal
            medido = 4 * sum(a < 0 <= b for a, b in zip(bloco, bloco[1:]))
            exigir(abs(medido - esperado) <= 4, f"{caminho} faixa {ordinal}, canal {canal}, "
                   f"t={centro} ms, esperado {esperado} Hz, medido {medido} Hz")
    return hashlib.sha256(dados).hexdigest()


def verificar():
    referencia, identidades, linhas = {}, {}, []
    for nome, (som, texto, modo) in ORDEM.items():
        caminho = PASTA / (nome + ".mkv")
        meta = ler(caminho)
        exigir(len(meta["streams"]) == 1 + len(som) + len(texto), "quantidade de faixas divergente")
        previstos = [("video", 0), *(("audio", int(i)) for i in som),
                     *(("subtitle", int(i)) for i in texto)]
        trilhas = []
        for i, (tipo, indice) in enumerate(previstos):
            f = meta["streams"][i]
            exigir((f["index"], f["codec_type"], f["time_base"]) == (i, tipo, "1/1000"),
                   "fluxo ou base de tempo divergente")
            pacotes = [p for p in meta["packets"] if p["stream_index"] == i]
            pts = [int(p["pts"]) for p in pacotes]
            dados = tuple(tuple(p[k] for k in ("pts", "dts", "duration", "size", "flags", "data_hash"))
                          for p in pacotes)
            sequencia = hashlib.sha256(json.dumps(dados, separators=(",", ":")).encode()).hexdigest()
            canais = hz = audio_sha = ""
            if tipo == "video":
                ident = "video"
                exigir((f["codec_name"], f["width"], f["height"], f["r_frame_rate"], len(pts)) ==
                       ("h264", 320, 180, "24/1", 96), "vídeo alterado")
            elif tipo == "audio":
                ident, idioma, titulo, canais, hz = SOM[indice]
                if modo == "iguais" and indice in (2, 3):
                    titulo = "Principal"
                exigir((f["codec_name"], f["channels"], f["sample_rate"],
                        f["tags"]["language"], f["tags"]["title"]) ==
                       ("ac3", canais, "48000", idioma, titulo), "metadados de áudio alterados")
                exigir(f["channel_layout"] == ("stereo" if canais == 2 else "5.1(side)"),
                       "disposição dos canais alterada")
                exigir(len(pts) == 125 and all(b - a == 32 for a, b in zip(pts, pts[1:])),
                       "cadência AC3 alterada")
                audio_sha = pcm(caminho, i - 1, canais, hz, pts[0])
            else:
                ident, idioma, titulo, dispo = TEXTO[indice]
                tem_flag = modo not in ("nomes", "cegas")
                if modo in ("flags", "cegas"):
                    titulo = ""
                exigir(f["codec_name"] == "subrip" and f["tags"]["language"] == idioma and
                       f["tags"].get("title", "") == titulo and
                       f["disposition"]["forced"] == (tem_flag and dispo == "forced") and
                       f["disposition"]["hearing_impaired"] == (tem_flag and dispo == "hearing_impaired"),
                       "metadados de legenda alterados")
                exigir(pts == [500, 2500], "marcas de legenda deslocadas")
                for p, marca in zip(pacotes, ("I", "R")):
                    alvo = hashlib.sha256(f"{ident}_{marca}".encode()).hexdigest()
                    exigir(p["data_hash"] == "SHA256:" + alvo and p["duration"] == 1000,
                           "texto ou duração da legenda incorretos")
            if nome == "base":
                exigir(sequencia not in referencia, "amostras ambíguas")
                referencia[sequencia] = (ident, audio_sha)
                linhas.append([ident, len(pts), pts[0], pts[-1], canais, hz, sequencia, audio_sha])
            exigir(referencia.get(sequencia) == (ident, audio_sha), f"conteúdo alterado em {nome}")
            trilhas.append(referencia[sequencia][0])
        identidades[nome] = {"a": trilhas[1:1 + len(som)], "s": trilhas[1 + len(som):]}
    with (PASTA / "amostras.csv").open("w", newline="") as f:
        csv_out = csv.writer(f, lineterminator="\n")
        csv_out.writerow(["sinal", "pacotes", "inicio_ms", "ultimo_pts_ms", "canais", "fl_hz",
                          "sha256_pacotes_e_tempos", "sha256_pcm_s16le"])
        csv_out.writerows(linhas)
    return identidades


if __name__ == "__main__":
    print(len(verificar()), "arquivos verificados")
