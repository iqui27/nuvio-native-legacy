#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f11-pausa.XXXXXX")
trap 'rm -rf "$work"' EXIT
gc=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; fi
"${CC:-cc}" -O1 -std=gnu11 -ffunction-sections -fdata-sections -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/f11_pausa.c src/ambiente.c "$gc" -lm -o "$work/pausa"
"$work/pausa"
