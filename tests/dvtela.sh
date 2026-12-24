#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# A maquina da tela do Dolby Vision em MKV (dvtela.h). Sem GL nem rede.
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
else
  INC="-Isrc $(pkg-config --cflags sdl2)"
fi
BIN=$(mktemp "${TMPDIR}/nuvio-dvtela-tests.XXXXXX")
trap 'rm -f "$BIN"' EXIT
cc $SAN_FLAGS src/dvtela.c tests/dvtela.c $INC -o "$BIN" -O1 -std=gnu11 -g \
  -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined -lm
"$BIN"
