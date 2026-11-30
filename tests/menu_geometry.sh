#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-menu-geometry.XXXXXX")"
trap 'rm -f "$binary"' EXIT
cc -ffunction-sections -fdata-sections tests/menu_geometry.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  -Wl,-dead_strip -o "$binary"
"$binary"
