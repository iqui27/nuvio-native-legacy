#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "$TMPDIR/nuvio-parsers-adversarial.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
# A regressao existe para UB/overflow; o sanitizador nao e opcional aqui.
flags=(-O1 -g -Wall -Wextra -Wno-unused-parameter   -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
cc "${flags[@]}" -DESMAECER_SEM_GFX -Isrc \
  tests/parsers_adversarial.c \
  src/m3u_parse.c src/xmltv.c src/legenda.c src/asssinais.c src/assrender.c \
  src/esmaecer.c src/assperf.c src/asspeso.c src/assfios.c \
  src/seekrvtt.c src/js.c src/redeurl.c \
  -lz -pthread -lm -o "$DIR/teste"
timeout 60 "$DIR/teste"
