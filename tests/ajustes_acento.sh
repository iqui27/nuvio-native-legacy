#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-ajustes-acento.XXXXXX")"
trap 'rm -f "$binary"' EXIT
case "$(uname -s)" in
  Darwin) strip=-Wl,-dead_strip ;;
  *) strip=-Wl,--gc-sections ;;
esac
"${CC:-cc}" -O1 -ffunction-sections -fdata-sections -Isrc \
  $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf) \
  tests/ajustes_acento.c src/corviva.c "$strip" -o "$binary" -lm
"$binary"
