#!/bin/bash
# Chip de genero na pagina de colecao (issue #656).
set -euo pipefail
cd "$(dirname "$0")/.."
sources=()
flags=(-O1 -g)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/vertudo.c|src/descoberta.c) continue;; esac
  sources+=("$source")
done
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-colecao-genero.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a deps <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=(-D_GNU_SOURCE "${deps[@]}")
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  libs+=(-lm -lpthread -ldl)
fi
"${CC:-cc}" "${sources[@]}" tests/colecao_genero.c tests/colecao_genero_desc.c -Isrc \
  -o "$bin" "${flags[@]}" "${libs[@]}" -Wno-deprecated-declarations
"$bin"
