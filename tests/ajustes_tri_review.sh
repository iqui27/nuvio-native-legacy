#!/bin/bash
# Reviewed home metadata and dependency rendering, with isolated GL fixtures.
set -eu
cd "$(dirname "$0")/.."
scratch="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tri-review.XXXXXX")"
trap 'rm -rf "$scratch"' EXIT
source_root="$PWD"
if [ "${1:-}" = --baseline ]; then
  git archive "$2" src | tar -x -C "$scratch"
  mkdir "$scratch/tests"
  cp tests/ajustes_tri_review.c "$scratch/tests/"
  source_root="$scratch"
  shift 2
fi
sources=()
for source in "$source_root"/src/*.c "$source_root"/src/dts/*.c; do
  case "$source" in */main.c|*/ajustes.c) continue;; esac
  sources+=("$source")
done
binary="$scratch/check"
if [ "$(uname -s)" = Darwin ]; then
  cc -DAJUSTES_TESTE "${sources[@]}" "$source_root/tests/ajustes_tri_review.c" -I"$source_root/src" -Itests -o "$binary" \
    -O1 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cflags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  objs=("${sources[@]}")
  if [ -n "${NUVIO_TEST_OBJS:-}" ]; then objs=("$NUVIO_TEST_OBJS"/*.o); fi
  ${CC:-gcc} -DAJUSTES_TESTE "${objs[@]}" "$source_root/tests/ajustes_tri_review.c" -I"$source_root/src" -Itests -o "$binary" -O1 -D_GNU_SOURCE $cflags $libs -lm -lpthread -ldl
fi
if [ "$#" -gt 0 ]; then mkdir -p "$1"; fi
"$binary" "$@"
