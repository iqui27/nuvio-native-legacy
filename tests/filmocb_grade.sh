#!/bin/bash
# Regras da ficha da pessoa no Cinema B que nao precisam de renderer. Ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-filmocb-grade.XXXXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function
       -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2
          -Wl,-dead_strip -Wl,-undefined,dynamic_lookup -lm)
else
  read -r -a sdk <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk[@]}" -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -lm -pthread)
fi
cc tests/filmocb_grade.c src/descoberta.c src/idioma.c "${flags[@]}" -o "$dir/test"
"$dir/test"
