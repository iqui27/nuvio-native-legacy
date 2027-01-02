#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ws-cw.XXXXXX")
trap 'rm -rf "$work"' EXIT

if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
fi
cc src/catalogo.c src/progresso.c src/cwordem.c src/cwretido.c \
  tests/watchstate_cw.c tests/watchstate_cw_stub.c src/cotacat.c \
  src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
  tests/discovery_boundary_stub.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$work/t" -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function "${GC[@]}"
"$work/t"
