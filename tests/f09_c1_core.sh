#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

FLAGS=""
if [ "${SANITIZE:-0}" = 1 ]; then
  FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
fi

SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2")
BIN=$(mktemp "${TMPDIR:-/tmp}/nuvio-f09-c1-core.XXXXXX")
trap 'rm -f "$BIN"' EXIT

cc $FLAGS -Wall -Wextra -Werror -O1 -g -Isrc $SDL_CFLAGS \
  src/modal21.c tests/f09_c1_core.c -lm -o "$BIN"
"$BIN"
