#!/bin/bash
# Ordenacao por visto da Biblioteca (#352). Roda sem janela.
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ordvisto-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ] && [ "$source" != src/biblioteca.c ]; then sources+=("$source"); fi
done
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  cflags+=(-D_GNU_SOURCE)
  libs+=(-lm -pthread -ldl)
fi
${CC:-cc} "${sources[@]}" tests/biblioteca_ordem_visto.c -Isrc -o "$tmp/t" \
  -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' -O1 -g -Wno-deprecated-declarations \
  "${cflags[@]}" "${libs[@]}"
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/t"
