#!/bin/bash
# Persistencia do texto/arte localizados ao reabrir o app (#1212).
set -euo pipefail
cd "$(dirname "$0")/.."
bin="${TMPDIR:-/tmp}/nuvio-localizar-restart"
cc -DNV_CAT_TEST_ANTES_TRAVA=nv_cat_teste_antes_trava \
  src/catalogo.c src/cwordem.c tests/localizar_restart.c src/cotacat.c \
  src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$bin" -O1 -g -pthread -L/opt/homebrew/lib -lSDL2 \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$bin"
