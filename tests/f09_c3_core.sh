#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

SAN_FLAGS=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
fi

SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2")
SDL_LIBS=$(pkg-config --libs sdl2 2>/dev/null || echo "-L/opt/homebrew/lib -lSDL2")

SO=$(uname -s)
if [ "$SO" = Darwin ]; then
  PLT=""
else
  PLT="-DNV_LINUX_DESKTOP"
fi

BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-f09-c3-core.XXXXXX")
trap 'rm -f "$BIN"' EXIT

cc $SAN_FLAGS -Wall -Wextra -Werror -O1 -g $PLT -DREGISTRO_TESTE -Isrc $SDL_CFLAGS \
  -Wno-format-truncation src/registro.c src/modal21.c tests/f09_c3_core.c $SDL_LIBS -lm -o "$BIN"
"$BIN"
