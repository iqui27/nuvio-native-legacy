#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
binary="$(mktemp "${TMPDIR:-/tmp}/nuvio-hero-botao-carrossel.XXXXXX")"
trap 'rm -f "$binary"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/home.c) continue;; esac
  sources+=("$source")
done
# Linux: SDL pelo pkg-config e GLESv2; o -framework OpenGL e do Darwin.
if [ "$(uname -s)" = Darwin ]; then
  nvgl=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a nvsdl <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
  nvgl=("${nvsdl[@]}" -lz -lGLESv2 -lm)
fi
cc -DNV_SHOT_HOOKS -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' "${sources[@]}" tests/hero_botao_carrossel.c -Isrc -o "$binary" \
  -O1 -g "${nvgl[@]}" -Wno-deprecated-declarations -Wno-macro-redefined
NUVIO_DADOS="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hbc-dados.XXXXXX")" "$binary"
