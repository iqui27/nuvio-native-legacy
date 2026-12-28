#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# A folha Digitar pelo celular (tests/digitar_celular.c).
set -eu
cd "$(dirname "$0")/.."
saida="${1:-}"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-shot-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" = "src/main.c" ] && continue
  [ "$source" = "src/companionui.c" ] && continue
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  CFLAGS="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -lm -lpthread"
fi
# shellcheck disable=SC2086
cc "${sources[@]}" tests/digitar_celular.c -Isrc -o "$tmp/t" -O1 -g $CFLAGS $LIBS
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" SDL_AUDIODRIVER=dummy "$tmp/t" ${saida:+"$saida"}
