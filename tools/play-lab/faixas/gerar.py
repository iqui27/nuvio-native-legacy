"""Sinais próprios e remuxes por cópia. Não abre entradas de rede."""
from pathlib import Path
import subprocess

PASTA = Path("amostras")
# Identidade, idioma Matroska, título, canais e frequência FL em Hz.
SOM = [
    ("pt51", "por", "Principal", 6, 400),
    ("en51", "eng", "Original", 6, 760),
    ("pt20", "por", "Principal", 2, 1080),
    ("coment", "por", "Comentario do diretor", 2, 1360),
]
TEXTO = [
    ("inteira", "por", "Full", "0"),
    ("forcada", "por", "Forced", "forced"),
    ("sdh", "por", "SDH", "hearing_impaired"),
    ("ingles", "eng", "Full", "0"),
]
# Índices das tabelas acima. Variam a ordem e os metadados. Nas duas
# variantes "dupla" só ficam os áudios estéreo. Sempre por cópia de pacotes.
ORDEM = {
    "base": ("0123", "0123", "tudo"),
    "idioma": ("1023", "3012", "tudo"),
    "canais": ("2103", "0123", "tudo"),
    "comentario": ("3102", "0123", "tudo"),
    "inversao": ("0132", "0123", "tudo"),
    "iguais": ("0123", "0123", "iguais"),
    "iguais_inv": ("0132", "0123", "iguais"),
    "forcada": ("0123", "1023", "tudo"),
    "sdh": ("0123", "2103", "tudo"),
    "nomes": ("0123", "0123", "nomes"),
    "nomes_inv": ("0123", "1203", "nomes"),
    "flags": ("0123", "0123", "flags"),
    "flags_inv": ("0123", "1203", "flags"),
    "cegas": ("0123", "0123", "cegas"),
    "cegas_inv": ("0123", "1203", "cegas"),
    "dupla": ("23", "0123", "tudo"),
    "dupla_inv": ("32", "0123", "tudo"),
}


def ffmpeg(*opcoes):
    return subprocess.check_output(
        ["nice", "-n", "19", "ffmpeg", "-nostdin", "-hide_banner", "-v", "error", "-n",
         "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1", *opcoes],
        timeout=90,
    )


def senos(canais, base):
    tons = [64 if i == 3 else base + i * 40 for i in range(canais)]
    eq = "|".join(f"0.04*sin(2*PI*{f}*t)" for f in tons)
    mapa = "5.1" if canais == 6 else "stereo"
    return f"aevalsrc={eq}:s=48000:d=4:c={mapa}"


def metadados(som, subtitulos, modo):
    args = []
    for k, indice in enumerate(som):
        _, idioma, nome, _, _ = SOM[int(indice)]
        if modo == "iguais" and indice in "23":
            nome = "Principal"
        args += [f"-metadata:s:a:{k}", f"language={idioma}",
                 f"-metadata:s:a:{k}", f"title={nome}", f"-disposition:a:{k}", "0"]
    for k, indice in enumerate(subtitulos):
        _, idioma, nome, flag = TEXTO[int(indice)]
        if modo in ("flags", "cegas"):
            nome = ""
        if modo in ("nomes", "cegas"):
            flag = "0"
        args += [f"-metadata:s:s:{k}", f"language={idioma}", f"-metadata:s:s:{k}", f"title={nome}",
                 f"-disposition:s:{k}", flag]
    return args


def gerar():
    PASTA.mkdir(mode=0o700)
    args = ["-f", "lavfi", "-i", "testsrc2=size=320x180:rate=24:duration=4"]
    for _, _, _, canais, hz in SOM:
        args += ["-f", "lavfi", "-i", senos(canais, hz)]
    for nome, *_ in TEXTO:
        srt = PASTA / (nome + ".srt")
        srt.write_text(f"1\n00:00:00,500 --> 00:00:01,500\n{nome}_I\n\n"
                       f"2\n00:00:02,500 --> 00:00:03,500\n{nome}_R\n\n")
        args += ["-protocol_whitelist", "file", "-i", str(srt)]
    for i in range(9):
        args += ["-map", f"{i}:0"]
    base = PASTA / "base.mkv"
    ffmpeg(*args, "-c:v", "libx264", "-threads:v", "1", "-preset", "ultrafast",
           "-g", "24", "-sc_threshold", "0", "-c:a", "ac3", "-threads:a", "1",
           "-b:a", "448k", "-c:s", "srt", *metadados(*ORDEM["base"]), str(base))
    remuxar(ORDEM)


def remuxar(variantes):
    base = PASTA / "base.mkv"
    for nome in variantes:
        som, textos, modo = ORDEM[nome]
        if nome == "base":
            continue
        mapas = []
        for tipo, lista in (("a", som), ("s", textos)):
            for i in lista:
                mapas += ["-map", f"0:{tipo}:{i}"]
        ffmpeg("-protocol_whitelist", "file", "-copyts", "-i", str(base), "-map", "0:v:0", *mapas,
               "-c", "copy", "-avoid_negative_ts", "disabled", *metadados(som, textos, modo),
               str(PASTA / (nome + ".mkv")))


if __name__ == "__main__":
    gerar()
