#!/bin/bash
set -eu
export TMPDIR="${TMPDIR:-/tmp}"
tmp=$(mktemp -d "${TMPDIR%/}/nuvio-cwordem-desc.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/progresso.c src/cwordem.c src/cwretido.c tests/cwordem_desc.c tests/discovery_boundary_stub.c \
  src/cotacat.c src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$tmp/test" -O1 -g -Wall -Wno-deprecated-declarations -Wno-macro-redefined \
  -Wno-unused-function -L/opt/homebrew/lib -lSDL2
"$tmp/test"
