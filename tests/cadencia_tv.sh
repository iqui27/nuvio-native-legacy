#!/bin/bash
# Native GL test (Mac). Synthetic textures and a private data directory.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-cadencia.XXXXXX")
trap 'rm -rf "$work"' EXIT
src=(tests/cadencia_tv.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/detail.c) continue;; esac
  src+=("$f")
done
flags='-O1 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/test" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir "$work/dados"
NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados" "$work/test"
