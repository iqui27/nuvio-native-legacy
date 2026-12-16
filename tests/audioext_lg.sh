#!/bin/bash
# Audio from another version through the real webOS branch of src/video.c
# (converter and bus dubbed, like tests/dvaudio_lg.sh). Offline.
set -euo pipefail
cd "$(dirname "$0")/.."
SO=$(uname -s)
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-audioext-lg.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
flags=(-O1 -g -std=gnu11 -Wno-deprecated-declarations -Wno-macro-redefined -w)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
if [ "$SO" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a dep_inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a dep_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  inc=(-Isrc "${dep_inc[@]}")
  libs=("${dep_libs[@]}" -ldl -pthread -lm)
  flags+=(-DNV_LINUX_DESKTOP)
fi
obj="${TMPDIR:-/tmp}/nuvio-audioext-lg-obj"
[ "${SANITIZE:-0}" = 1 ] && obj="${obj}-san"
mkdir -p "$obj"
objs=()
pids=()
njobs=0
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/video.c) continue;; esac
  o="$obj/$(echo "$source" | tr / _).o"
  objs+=("$o")
  if [ ! -f "$o" ] || [ "$source" -nt "$o" ]; then
    cc "${flags[@]}" "${inc[@]}" -c "$source" -o "$o" &
    pids+=($!)
    njobs=$((njobs + 1))
    if [ "$njobs" -ge 8 ]; then
      for p in "${pids[@]}"; do wait "$p"; done
      pids=(); njobs=0
    fi
  fi
done
for p in "${pids[@]}"; do wait "$p"; done
cc "${flags[@]}" -UNV_LINUX_DESKTOP "${inc[@]}" "${objs[@]}" tests/audioext_lg.c -o "$dir/test" "${libs[@]}"
"$dir/test"
