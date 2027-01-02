#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Every enum option is in TELA once, or excluded on this platform.
#   bash tests/ajustes_tela_cobre_enum.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
binary="$(mktemp ${TMPDIR:-/tmp}/nuvio-aj-tela-enum.XXXXXX)"
trap 'rm -f "$binary"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  cc "${sources[@]}" tests/ajustes_tela_cobre_enum.c -Isrc -o "$binary" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cflags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  objs=("${sources[@]}")
  if [ -n "${NUVIO_TEST_OBJS:-}" ]; then objs=("$NUVIO_TEST_OBJS"/*.o); fi
  ${CC:-gcc} "${objs[@]}" tests/ajustes_tela_cobre_enum.c -Isrc -o "$binary" -Itests -O1 -g -D_GNU_SOURCE $cflags $libs -lm -lpthread -ldl
fi
"$binary"
