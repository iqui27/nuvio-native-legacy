#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# O celular pareado no lugar do teclado (tests/busca_celular.c).
set -eu
cd "$(dirname "$0")/.."
saida="${1:-}"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-shot-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  CFLAGS="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -lm -lpthread"
fi
for tela in busca spotlight; do
  sources=()
  for source in src/*.c src/dts/*.c; do
    [ "$source" = "src/main.c" ] && continue
    [ "$source" = "src/$tela.c" ] && continue
    sources+=("$source")
  done
  def=""; [ "$tela" = spotlight ] && def="-DSPOT"
  # shellcheck disable=SC2086
  cc "${sources[@]}" tests/busca_celular.c $def -Isrc -o "$tmp/$tela" -O1 -g $CFLAGS $LIBS
  mkdir -p "$tmp/dados-$tela"
  NUVIO_DADOS="$tmp/dados-$tela" SDL_AUDIODRIVER=dummy "$tmp/$tela" ${saida:+"$saida"}
done
