#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/relacionados.XXXXXX")
trap 'rm -f "$out"' EXIT
strip=-Wl,-dead_strip
if [[ $(uname -s) == Linux ]]; then strip=-Wl,--gc-sections; fi
cc -O1 -g -Isrc -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections \
  tests/relacionados.c src/js.c -lpthread -lm "$strip" -o "$out"
"$out"
