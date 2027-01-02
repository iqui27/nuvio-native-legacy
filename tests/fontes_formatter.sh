#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# #479: hidden-window RGB/alpha pixel assertions and zero-rasterization regression; no network.
set -euo pipefail
cd "$(dirname "$0")/.."
FF_DIR=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-fontes-formatter.XXXXXX)
trap 'rm -rf "$FF_DIR"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [[ "$source" != src/main.c && "$source" != src/streams.c ]] && sources+=("$source")
done
flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
libs=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs+=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  # Linux: SDL/OpenGL saem do pkg-config do sistema.
  read -r -a sdk <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdklibs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=("${sdk[@]}")
  libs+=("${sdklibs[@]}" -lz -lGL -lm -lpthread -ldl)
fi
cc "${sources[@]}" tests/fontes_formatter.c -o "$FF_DIR/test" "${flags[@]}" "${libs[@]}"
NUVIO_DADOS="$FF_DIR" "$FF_DIR/test" "$@"
