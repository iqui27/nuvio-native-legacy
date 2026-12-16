#!/usr/bin/env bash
# Fluxo 05 · Onda 1 · Trilha 1C: DVR (D-01..03 + confirmacao) & Companion (D-04a..d, D-08, VM12).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f05-1c.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c) continue;; esac
  sources+=("$source")
done

cache="${TMPDIR:-/tmp}/nuvio-f05-1c-obj-$(basename "$PWD")"
cc_bin="${CC:-cc}"
flags=(-std=gnu11 -Isrc -O0 -g -Wno-deprecated-declarations -Wno-macro-redefined)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP)
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
cache="${cache}-$(basename "$cc_bin")"
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  cache="${cache}-san"
fi
mkdir -p "$cache"

objects=()
for source in "${sources[@]}"; do
  object="$cache/$(basename "$source").o"
  if [[ ! -f "$object" || "$source" -nt "$object" ]]; then
    "$cc_bin" "${flags[@]}" -c "$source" -o "$object"
  fi
  objects+=("$object")
done

"$cc_bin" "${flags[@]}" tests/f05_1c_mv_dvr.c "${objects[@]}" -o "$work/test" "${libs[@]}"
"$work/test" | grep -v '^\[dados\]'
