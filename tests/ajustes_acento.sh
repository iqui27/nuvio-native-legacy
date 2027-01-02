#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-ajustes-acento.XXXXXX")"
trap 'rm -f "$binary"' EXIT
case "$(uname -s)" in
  Darwin) strip=-Wl,-dead_strip ;;
  *) strip=-Wl,--gc-sections ;;
esac
if [ "$(uname -s)" = Darwin ] || ! command -v pkg-config >/dev/null 2>&1; then
  inc="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
else
  inc="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
fi
"${CC:-cc}" -O1 -ffunction-sections -fdata-sections -Isrc \
  $inc \
  tests/ajustes_acento.c src/corviva.c "$strip" -o "$binary" -lm
"$binary"
