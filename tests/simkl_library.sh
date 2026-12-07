#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tests/fixtures/simkl_library.py "$tmp/fixture.json"
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  strip=-Wl,-dead_strip
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  strip=-Wl,--gc-sections
fi
${CC:-cc} tests/simkl_library.c tests/simkl_library_grid.c src/js.c src/buscanorm.c \
  -Isrc -O1 -ffunction-sections -fdata-sections "${cflags[@]}" "$strip" -lpthread -lm -o "$tmp/test"
"$tmp/test" "$tmp/fixture.json"
