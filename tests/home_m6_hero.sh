#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
flags=(-Wl,--gc-sections)
if [ "$(uname -s)" = Darwin ]; then flags=(-Wl,-dead_strip); fi
cc -Isrc $(pkg-config --cflags sdl2) -DCURADORIA_TESTE -ffunction-sections -fdata-sections \
  tests/home_m6_hero.c src/homem6.c src/ajustes.c src/corviva.c "${flags[@]}" -lm -o "$out/hero"
"$out/hero"
