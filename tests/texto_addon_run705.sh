#!/bin/bash
# #705: equivalencia exata da decomposicao em corridas do texto de addon
# (addonRun otimizado x referencia original, corrida a corrida).
set -euo pipefail
export TMPDIR="${TMPDIR:-/tmp}"
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do [ "$source" != src/main.c ] && [ "$source" != src/text.c ] && sources+=("$source"); done
cc -O1 -g "${sources[@]}" tests/texto_addon_run705.c -Isrc -o "$TMPDIR/nuvio-addonrun705" \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
work=$(mktemp -d "$TMPDIR/nuvio-addonrun705.XXXXXX")
trap 'rm -rf "$work"' EXIT
NUVIO_DADOS="$work" "$TMPDIR/nuvio-addonrun705"
