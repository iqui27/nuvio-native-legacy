#!/bin/bash
# Regressao host da #910: handoff Android -> mkvass por TrackNumber real.
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
python3 tests/android_ass910.py

DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-android-ass910.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
python3 - "$DIR/ass910.mkv" <<'PY'
import sys, pathlib
out = pathlib.Path(sys.argv[1])
def el(i,b):
    return i.to_bytes((i.bit_length()+7)//8,'big') + (0x10000000|len(b)).to_bytes(4,'big') + b
def u(i,n): return el(i,n.to_bytes(4,'big'))

def entrada(numero, codec, nome=b'', priv=b''):
    corpo = u(0xd7,numero) + u(0x83,17) + el(0x86,codec.encode())
    if nome: corpo += el(0x536e,nome)
    if priv: corpo += el(0x63a2,priv)
    corpo += el(0x22b59c,b'eng')
    return el(0xae,corpo)

priv = b"""[Script Info]
ScriptType: v4.00+
PlayResX: 1280
PlayResY: 720

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Default,Arial,48,&H00FFFFFF,&H000000FF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,10,1

[Events]
"""
# A primeira TrackEntry e a faixa errada (TrackNumber 3). A ASS desejada e a
# TrackNumber 6; a posicao na lista/ordinal seria outra coisa.
tr = el(0x1654ae6b,
        entrada(3,'S_TEXT/UTF8',b'Wrong') +
        entrada(6,'S_TEXT/ASS',b'Signs & Songs',priv))
body = u(0xe7,1000)
rel = []
def bloco(track, t, dur, payload):
    global body
    rel.append(len(body))
    raw = bytes([0x80 + track]) + t.to_bytes(2,'big',signed=True) + b'\x00' + payload.encode()
    body += el(0xa0,el(0xa1,raw)+u(0x9b,dur))

bloco(6,250,2000,'1,0,Default,,0,0,0,,Hello\\Nnormal dialogue')
bloco(6,300,1800,'2,0,Default,,0,0,0,,{\\pos(640,100)}SIGN SONG')
cluster = el(0x1f43b675,body)
sh = el(0x114d9b74,el(0x4dbb,el(0x53ab,bytes.fromhex('1c53bb6b'))+u(0x53ac,0)))
sh = el(0x114d9b74,el(0x4dbb,el(0x53ab,bytes.fromhex('1c53bb6b'))+u(0x53ac,len(sh)+len(tr)+len(cluster))))
cues = el(0x1c53bb6b,b''.join(
    el(0xbb,u(0xb3,t)+el(0xb7,u(0xf7,6)+u(0xf1,len(sh)+len(tr))+u(0xf0,r)))
    for t,r in zip((1250,1300),rel)))
out.write_bytes(el(0x1a45dfa3,el(0x4282,b'matroska')) + el(0x18538067,sh+tr+cluster+cues+el(0xec,b'\0'*512)))
PY
cc -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g -Wall -Wextra -DMKVASS_RANGES_POR_SEG=1000 tests/android_ass910_mkv.c \
  src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/legenda.c src/asssinais.c \
  tests/mkvass_i18n.c src/assrender.c src/dados.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c \
  -o "$DIR/test" -lz -lm
mkdir "$DIR/dados"
NUVIO_DADOS="$DIR/dados" "$DIR/test" "$DIR/ass910.mkv"
cc -DNV_ANDROID -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g -Wall -Wextra -DMKVASS_RANGES_POR_SEG=1000 tests/android_ass910_mkv.c \
  src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/legenda.c src/asssinais.c \
  tests/mkvass_i18n.c src/assrender.c src/dados.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c \
  -o "$DIR/test-android" -lz -lm
mkdir "$DIR/dados-android"
NUVIO_DADOS="$DIR/dados-android" "$DIR/test-android" "$DIR/ass910.mkv"
