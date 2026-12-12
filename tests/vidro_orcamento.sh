#!/bin/bash
# Orcamento do vidro da Home e do menu de contexto. Ver tests/vidro_orcamento.c.
#
#   bash tests/vidro_orcamento.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-vidro-orc.XXXXXX")
trap 'rm -rf "$work"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" != src/main.c ] && sources+=("$source")
done
flags=(-O1 -g -Isrc -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a cflags <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${cflags[@]}")
  libs+=(-ldl -pthread -lm)
  if [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"
  fi
fi
cc "${flags[@]}" "${sources[@]}" tests/vidro_orcamento.c -o "$work/test" "${libs[@]}"
"$work/test"
