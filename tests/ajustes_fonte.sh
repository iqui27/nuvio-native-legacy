#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Fonte da interface: rotulo, renderer, persistencia e isolamento do sync.
#
#   bash tests/ajustes_fonte.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  libs=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a libs <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  libs+=(-std=gnu11 -DNV_LINUX_DESKTOP -Itests -lm -lpthread -ldl)
fi
cc "${sources[@]}" tests/ajustes_fonte.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-ajustes-padroes \
  -O1 -g "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-ajustes-padroes
