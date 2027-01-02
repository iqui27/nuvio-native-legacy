#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guialayout.XXXXXX")
trap 'rm -rf "$work"' EXIT
node tests/guialayout_html5.cjs
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"
# guiav5_bugs.c exercises the app's production preview audio dispatch.
cp src/guide_audio.inc "$work/guide_audio.inc"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c) continue;; esac
  sources+=("$source")
done
cache="${TMPDIR:-/tmp}/nuvio-guialayout-$(basename "$PWD")"
mkdir -p "$cache"
cc_bin="${CC:-cc}"
flags=(-std=gnu11 -Isrc -O0 -g -Wno-deprecated-declarations)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP)
  sdk_flags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)
  sdk_libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)
  read -r -a sdk_flags <<< "$sdk_flags"
  read -r -a sdk_libs <<< "$sdk_libs"
  flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  cache="${cache}-san"
  mkdir -p "$cache"
fi
objects=()
for source in "${sources[@]}"; do
  object="$cache/$(basename "$source").o"
  if [[ ! -f "$object" || "$source" -nt "$object" ]]; then
    "$cc_bin" "${flags[@]}" -c "$source" -o "$object"
  fi
  objects+=("$object")
done
"$cc_bin" "${flags[@]}" -I"$work" tests/guialayout.c "${objects[@]}" -o "$work/test" "${libs[@]}"
"$work/test"
video_objects=()
for object in "${objects[@]}"; do
  [[ "$object" == */player.c.o ]] || video_objects+=("$object")
done
"$cc_bin" "${flags[@]}" tests/guialayout_video.c src/guia.c src/guiav5ui.c "${video_objects[@]}" -o "$work/video" "${libs[@]}"
"$work/video"
bash tests/guiav5.sh
bash tests/guiav5_epg_lifetime.sh
