#!/bin/bash
# Texto e logo no idioma para o titulo em destaque (tests/localizar_destaque.c).
set -euo pipefail
cd "$(dirname "$0")/.."
bin="${TMPDIR:-/tmp}/nuvio-localizar-destaque"
for flag in "" "-DNV_POSTER_TMDB_LOCAL=1"; do
  cc ${flag} src/posterprov.c \
  src/catalogo.c src/cwordem.c tests/localizar_destaque.c src/cotacat.c \
  src/artehero.c src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$bin" -O1 -g -pthread -L/opt/homebrew/lib -lSDL2 \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
  "$bin"
done
