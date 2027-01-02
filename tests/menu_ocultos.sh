#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# #162: itens escondidos da barra lateral. Ver o .c.
#
#   bash tests/ajustes_envio_auto.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c) continue;; esac
  sources+=("$source")
done
if [[ "$OSTYPE" == darwin* ]]; then
  cc "${sources[@]}" tests/menu_ocultos.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-menu-ocultos \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cc "${sources[@]}" tests/menu_ocultos.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-menu-ocultos \
    -O1 -g -I/usr/include/SDL2 \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -lGL -lm -ldl -lpthread \
    -Wno-deprecated-declarations -Wno-macro-redefined
fi
${TMPDIR:-/tmp}/nuvio-menu-ocultos
