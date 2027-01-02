#!/bin/bash
# Manage sources: remove, edit and refresh one. Pictures: bash tests/guiav5_fontes.sh <dir>. See tests/guiav5_fontes.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontes.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"; mkdir -p "$NUVIO_DADOS" "$work/obj"
flags=(-std=gnu11 -O1 -g -Isrc -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP)
  read -r -a a <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"; flags+=("${a[@]}")
  read -r -a b <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  libs=("${b[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
sources=(tests/guiav5_fontes.c)
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/guiav5ui.c) ;; *) sources+=("$s");; esac
done
jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
printf '%s\0' "${sources[@]}" | xargs -0 -n 1 -P "$jobs" bash -c '
  w="$1"; shift; src="${@: -1}"; set -- "${@:1:$#-1}"
  cc "$@" -c "$src" -o "$w/obj/${src//\//_}.o"' _ "$work" "${flags[@]}"
cc "$work"/obj/*.o -o "$work/test" "${libs[@]}"
[ "$(uname -s)" = Darwin ] || export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"
"$work/test" ${1:+"$1"}
