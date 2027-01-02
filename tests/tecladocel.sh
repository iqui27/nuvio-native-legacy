#!/bin/bash
# A folha "Digitar pelo celular", sem janela e sem rede.
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do case "$source" in src/main.c|src/tecladocel.c) continue;; esac; sources+=("$source"); done
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-tecladocel.XXXXXX")"
trap 'rm -rf "$binary" "$binary.dSYM"' EXIT
flags=(-DAJUSTES_TESTE -DNV_TESTE_TECLADOCEL -Isrc -Itests -O1 -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  cc "${sources[@]}" tests/tecladocel.c "${flags[@]}" -o "$binary" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
else
  ${CC:-gcc} "${sources[@]}" tests/tecladocel.c "${flags[@]}" -D_GNU_SOURCE $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -o "$binary" \
    $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl
fi
"$binary"
