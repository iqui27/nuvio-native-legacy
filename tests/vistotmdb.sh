#!/bin/bash
# Vistos de id sem "tt": tmdb:/jf: nao sao cortados no primeiro ':'.
#   bash tests/vistotmdb.sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-vistotmdb-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  src/vistonao.c src/vistoep.c src/contapend.c src/contalib.c src/js.c src/jsw.c tests/vistotmdb.c \
  -o "$tmp/vistotmdb" -lpthread
"$tmp/vistotmdb"
