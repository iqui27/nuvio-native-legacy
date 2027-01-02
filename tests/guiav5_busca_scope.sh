#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-g5-busca-scope.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/data"
mkdir -p "$NUVIO_DADOS"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname)" = Darwin ]; then
  cc "${sources[@]}" tests/guiav5_busca_scope.c -DTEST_GUIDE_DOCK=1 -Isrc \
    -o "$work/test" -O0 -g -I/opt/homebrew/include \
    -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations
  sandbox-exec -p '(version 1)(allow default)(deny network-outbound)' "$work/test"
else
  cc -DNV_LINUX_DESKTOP "${sources[@]}" tests/guiav5_busca_scope.c -DTEST_GUIDE_DOCK=1 -Isrc \
    -o "$work/test" -O0 -g $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) \
    -lGLESv2 -lz -lm -pthread -ldl -Wno-deprecated-declarations
  "$work/test"
fi
