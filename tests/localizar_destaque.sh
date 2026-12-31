#!/bin/bash
# Texto e logo no idioma para o titulo em destaque (tests/localizar_destaque.c).
set -euo pipefail
cd "$(dirname "$0")/.."
bin="${TMPDIR:-/tmp}/nuvio-localizar-destaque"
cc src/posterprov.c src/layout.c \
  src/catalogo.c src/cwordem.c tests/localizar_destaque.c src/cotacat.c \
  src/artehero.c src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$bin" -O1 -g -pthread -L/opt/homebrew/lib -lSDL2 \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$bin"
"$bin" --poster

# Android TV/Google TV compila com NV_TOUCH_UI: o modo TV em execucao precisa
# manter a localizacao dos IDs TMDB (a exclusao e so do modo mobile).
cc src/posterprov.c src/layout.c \
  src/catalogo.c src/cwordem.c tests/localizar_destaque.c src/cotacat.c \
  src/artehero.c src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -DNV_TOUCH_UI -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$bin-touch" -O1 -g -pthread -L/opt/homebrew/lib -lSDL2 \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$bin-touch"
"$bin-touch" --poster
