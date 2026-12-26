#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
if [ "$(uname)" = Darwin ]; then
  plat="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wl,-dead_strip -Wl,-undefined,dynamic_lookup"
else
  plat="-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf) -ffunction-sections -fdata-sections
    -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all $(pkg-config --libs sdl2) -lm -pthread"
fi
cc tests/agenda_geometry.c src/layout.c -DNV_TOUCH_UI -O1 -Isrc \
  -Wno-deprecated-declarations -Wno-macro-redefined $plat -o "$work/agenda-geometry"
"$work/agenda-geometry"
