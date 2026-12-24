#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
work=$(mktemp -d "$TMPDIR/nuvio-f05-1e-vod.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c) continue;; esac
  sources+=("$source")
done

cc_bin="${CC:-cc}"
cache="$TMPDIR/nuvio-f05-1e-$(basename "$PWD")-$(basename "$cc_bin")"
flags=(-std=gnu11 -Isrc -O1 -g -Wno-deprecated-declarations -Wno-macro-redefined)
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
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  cache="${cache}-san"
fi
mkdir -p "$cache"

objects=()
pids=()
jobs=0
for source in "${sources[@]}"; do
  object="$cache/$(basename "$source").o"
  if [[ ! -f "$object" || "$source" -nt "$object" ]]; then
    "$cc_bin" "${flags[@]}" -c "$source" -o "$object" &
    pids+=($!)
    jobs=$((jobs + 1))
    if (( jobs >= 8 )); then
      wait "${pids[0]}"
      pids=("${pids[@]:1}")
      jobs=$((jobs - 1))
    fi
  fi
  objects+=("$object")
done
for pid in "${pids[@]}"; do wait "$pid"; done

"$cc_bin" "${flags[@]}" -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -Wno-unused-but-set-variable -Wno-format-truncation \
  tests/f05_1e_vod.c "${objects[@]}" -o "$work/test" "${libs[@]}"

if [[ $(uname -s) == Darwin ]]; then
  env -i PATH=/usr/bin:/bin HOME="$work" NUVIO_DADOS="$NUVIO_DADOS" \
    sandbox-exec -p '(version 1)(allow default)(deny network*)' "$work/test"
else
  ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$work/test"
fi
