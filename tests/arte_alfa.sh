#!/bin/bash
# Borda de logo sem franja (tests/arte_alfa.c).
# Uso: bash tests/arte_alfa.sh [pasta_png]
set -eu
cd "$(dirname "$0")/.."
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arte-alfa.XXXXXX")"
trap 'rm -rf "$dir"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  inc=(-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm)
fi
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/tex_cache.c) continue;; esac
  sources+=("$source")
done
cc -O1 -g "${sources[@]}" tests/arte_alfa.c -Isrc "${inc[@]}" "${libs[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined -o "$dir/teste"
TMPDIR="$dir" "$dir/teste" "$@"
