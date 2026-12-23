#!/bin/bash
# A previa da lista da Agenda nao some com a seta presa. Ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-agenda-previa.XXXXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2
          -Wl,-dead_strip -Wl,-undefined,dynamic_lookup -lm)
else
  read -r -a sdk <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk[@]}" -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -lm -pthread)
fi
cc tests/agenda_previa_tv.c src/layout.c "${flags[@]}" -o "$dir/test"
"$dir/test"
