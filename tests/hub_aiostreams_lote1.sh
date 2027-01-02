#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hub1.XXXXXX")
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
cc -Wall -Wextra -Werror -Wno-unused-parameter -DNV_SHOT_HOOKS -O1 -g -Isrc \
  tests/hub_aiostreams_lote1.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c \
  "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -o "$work/hub1"
"$work/hub1"
cc -Wall -Wextra -Werror -Wno-unused-parameter -DNV_SHOT_HOOKS -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g -Isrc \
  tests/hub_aiostreams_lote1.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c \
  "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -o "$work/hub1_asan"
"$work/hub1_asan"
