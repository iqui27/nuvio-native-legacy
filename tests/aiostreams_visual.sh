#!/bin/bash
# Offline parser/UI regression, including dashboard material and identity draws.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-visual.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
  SDL_C=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  SDL_L=(-L/opt/homebrew/lib -lSDL2)
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
  SDL_C=($(pkg-config --cflags sdl2))
  SDL_L=($(pkg-config --libs sdl2))
fi
if [ "${SANITIZE:-0}" = 1 ]; then GC+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc tests/aiostreams.c src/aiostreams.c src/js.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/badges.c -Isrc -o "$work/parser" -O1 -g \
  "${GC[@]}" "${SDL_C[@]}" -lm
"$work/parser"
cc tests/aiostreams_ui.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c -Isrc -o "$work/ui" -O1 -g \
  "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm
"$work/ui"
