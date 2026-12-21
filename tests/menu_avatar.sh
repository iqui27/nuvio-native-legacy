#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "$TMPDIR/nuvio-menu-avatar.XXXXXX")
trap 'rm -f "$bin"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  ldflags=(-Wl,-dead_strip)
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
else
  ldflags=(-Wl,--gc-sections)
  read -r -a cflags < <(pkg-config --cflags sdl2)
fi
"${CC:-cc}" -O1 -ffunction-sections -fdata-sections tests/menu_avatar.c -Isrc \
  -Wno-deprecated-declarations "${cflags[@]}" "${ldflags[@]}" -lm -o "$bin"
"$bin"
