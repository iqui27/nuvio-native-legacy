#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Bancada do #637 fora da suite: janela GL.
#   bash tests/arabe_negrito_player_shot.sh /tmp/nv-arabe-negrito /tmp/nv637/test2.mkv
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do [ "$source" != src/main.c ] && [ "$source" != src/video_mpv.c ] && [ "$source" != src/video_apple.m ] && sources+=("$source"); done
cc "${sources[@]}" tests/arabe_negrito_player_shot.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-arabe-negrito-shot \
  -O1 -g -DNV_ASS_LIBASS -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 $(pkg-config --cflags libass fribidi 2>/dev/null) \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL $(pkg-config --libs libass fribidi 2>/dev/null) \
  -Wno-deprecated-declarations -Wno-macro-redefined 2>&1 | grep -E "error" | head -10
[ -x ${TMPDIR:-/tmp}/nuvio-arabe-negrito-shot ] || exit 1
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
NUVIO_DADOS="$D" NUVIO_TESTE_DIR="$D" ${TMPDIR:-/tmp}/nuvio-arabe-negrito-shot "$@"
