#!/bin/bash
# Armazenamento: medir e apagar em pastas de verdade.   bash tests/lugares.sh
set -eu
cd "$(dirname "$0")/.."
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-lugares.XXXXXX")"
trap 'rm -f "$binary"' EXIT
if [ "$(uname -s)" = Darwin ]; then flags="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2"; else flags="$(pkg-config --cflags --libs sdl2) -D_GNU_SOURCE"; fi
cc tests/lugares.c src/lugares.c -Isrc -Itests -o "$binary" -O1 -g $flags -lpthread -Wno-macro-redefined
"$binary"
