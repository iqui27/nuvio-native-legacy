#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

SO=$(uname -s)
SAN_FLAGS=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi

if [ "$SO" = Darwin ]; then
  INC="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-lm -lpthread"
else
  INC="-Isrc $(pkg-config --cflags sdl2)"
  LIBS="-lm -lpthread"
fi

BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-f11-lote2-core.XXXXXX")
trap 'rm -f "$BIN"' EXIT

cc $SAN_FLAGS -O1 -std=gnu11 -g -Wall -Wextra -Werror -Wno-format-truncation \
  -Wno-deprecated-declarations $INC \
  src/pausao.c src/pausacom.c src/ambiente.c src/js.c \
  tests/f11_lote2_core.c -o "$BIN" $LIBS

"$BIN"
