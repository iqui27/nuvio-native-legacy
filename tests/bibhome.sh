#!/bin/bash
# #507: Library row on Home (off by default, saved titles when on).
#
#   bash tests/bibhome.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-bibhome.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir "$NUVIO_DADOS"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/home.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  cflags+=(-D_GNU_SOURCE)
  libs+=(-lm -pthread -ldl)
fi
${CC:-cc} "${sources[@]}" tests/bibhome.c -Isrc -o "$work/test" \
  -O1 -g -DNV_SHOT_HOOKS -Wno-deprecated-declarations "${cflags[@]}" "${libs[@]}"
"$work/test"
