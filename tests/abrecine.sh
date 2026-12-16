#!/bin/bash
# Abertura Cinema (#205 · F11-17/18 · M10): a regra da tela de abertura premium. Ver o .c.
set -eu
cd "$(dirname "$0")/.."
SO=$(uname -s)
SAN_FLAGS=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lm"
else
  INC="-Isrc $(pkg-config --cflags sdl2)"
  LIBS="-lm"
fi
BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-abrecine.XXXXXX")
trap 'rm -f "$BIN"' EXIT
cc $SAN_FLAGS -O1 -std=gnu11 -g -Wall -Wextra -Werror src/abrecine.c tests/abrecine.c $INC -o "$BIN" $LIBS
"$BIN"
