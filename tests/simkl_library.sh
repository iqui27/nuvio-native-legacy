#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tests/fixtures/simkl_library.py "$tmp/fixture.json"
if [ "$(uname -s)" = Darwin ]; then
  headers=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  dead_code=(-Wl,-dead_strip)
else
  read -r -a headers <<< "$(pkg-config --cflags sdl2)"
  dead_code=(-Wl,--gc-sections)
fi
cc tests/simkl_library.c tests/simkl_library_grid.c src/js.c -Isrc "${headers[@]}" \
  -O1 -ffunction-sections -fdata-sections "${dead_code[@]}" -lpthread -lm -o "$tmp/test"
"$tmp/test" "$tmp/fixture.json"
