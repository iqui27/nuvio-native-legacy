#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out=$(mktemp "${TMPDIR:-/tmp}/nuvio-canaljogo-tabela.XXXXXX")
trap 'rm -f "$out"' EXIT
read -r -a sdlflags <<< "$(pkg-config --cflags sdl2)"
cc "${flags[@]}" -std=gnu11 -Isrc "${sdlflags[@]}" -O1 -g -Wall -Wno-unused-function \
  tests/canaljogo_tabela.c -lm -o "$out"
"$out"
