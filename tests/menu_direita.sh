#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# #750: DIREITA na barra lateral nao abre a janela destacada. Ver o .c.
#
#   bash tests/menu_direita.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c) continue;; esac
  sources+=("$source")
done
if [[ "$OSTYPE" == darwin* ]]; then
  cc "${sources[@]}" tests/menu_direita.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-menu-direita \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cc "${sources[@]}" tests/menu_direita.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-menu-direita \
    -O1 -g -I/usr/include/SDL2 \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -lGL -lm -ldl -lpthread \
    -Wno-deprecated-declarations -Wno-macro-redefined
fi
${TMPDIR:-/tmp}/nuvio-menu-direita
