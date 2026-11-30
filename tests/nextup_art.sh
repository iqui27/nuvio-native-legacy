#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-nextup-art-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc src/catalogo.c src/progresso.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c src/artehero.c src/cwordem.c src/proximo.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/nextup_art.c \
  -Isrc -o "$tmp/test" -O1 -g -ffunction-sections -fdata-sections \
  "${nvport[@]}" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -Wno-deprecated-declarations -Wno-macro-redefined
"$tmp/test"
