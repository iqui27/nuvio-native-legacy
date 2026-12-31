#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/atualizacao.c) continue;; esac
  sources+=("$source")
done
cc "${sources[@]}" tests/atualizacao_agenda.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-atualizacao-agenda \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-atualizacao-agenda "$@"

# VIDAA: mesma unidade compilada com NV_VIDAA, que so existe nesse ramo.
cc "${sources[@]}" tests/atualizacao_vidaa.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-atualizacao-vidaa \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-atualizacao-vidaa
