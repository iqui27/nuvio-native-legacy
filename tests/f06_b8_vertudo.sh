#!/bin/bash
set -euo pipefail
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
SANITIZE="${SANITIZE:-0}"
SDL_INC=""
if [ -d /usr/include/SDL2 ]; then
  SDL_INC="-I/usr/include/SDL2"
elif command -v sdl2-config >/dev/null 2>&1; then
  SDL_INC="$(sdl2-config --cflags)"
fi
FLAGS=(-std=c11 -D_DEFAULT_SOURCE -DNV_LINUX_DESKTOP -Wall -Wextra -Werror -O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
if "$CC" --version 2>/dev/null | grep -qiE '(gcc|free software foundation)'; then
  FLAGS+=(-Wno-format-truncation -Wno-maybe-uninitialized)
fi
if [ -n "$SDL_INC" ]; then
  # shellcheck disable=SC2206
  FLAGS+=($SDL_INC)
fi
if [ "$SANITIZE" = "1" ]; then
  FLAGS+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
DIR=$(mktemp -d "${TMPDIR}/nuvio-f06-b8-vertudo.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
"$CC" "${FLAGS[@]}" tests/f06_b8_vertudo.c -o "$DIR/f06_b8_vertudo" -lm -lpthread
"$DIR/f06_b8_vertudo"
