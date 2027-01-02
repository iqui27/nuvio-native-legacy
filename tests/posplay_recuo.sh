#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-posplay-recuo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/dados"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/posplay.c) continue;; esac
  sources+=("$source")
done
flags=(-DNV_SHOT_HOOKS)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  inc=(-Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm)
  flags+=(-DNV_LINUX_DESKTOP)
fi
cc "${flags[@]}" "${sources[@]}" tests/posplay_recuo.c "${inc[@]}" -o "$dir/test" \
  -O1 -g "${libs[@]}" \
  -Wno-deprecated-declarations -Wno-macro-redefined
NUVIO_DADOS="$dir/dados" "$dir/test"
