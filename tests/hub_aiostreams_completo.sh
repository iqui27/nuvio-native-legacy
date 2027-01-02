#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hub-completo.XXXXXX")
trap 'rm -rf "$work"' EXIT
CC_BIN="${CC:-cc}"
if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
  SDL_C=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  SDL_L=(-L/opt/homebrew/lib -lSDL2)
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
  SDL_C=($(pkg-config --cflags sdl2))
  SDL_L=($(pkg-config --libs sdl2))
fi
SRCS=(tests/hub_aiostreams_completo.c src/aiostreams.c src/aiojson.c src/js.c src/jsw.c src/qr.c src/focus.c)
CFLAGS=(-Wall -Wextra -Werror -Wno-unused-parameter -O1 -g -Isrc)
if [ "${SANITIZE:-0}" = "1" ]; then
  "$CC_BIN" "${CFLAGS[@]}" -fsanitize=address,undefined -fno-omit-frame-pointer \
    "${SRCS[@]}" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -lpthread -o "$work/hub_completo_san"
  "$work/hub_completo_san"
  "$CC_BIN" "${CFLAGS[@]}" -DWAVE_HUB_WGT -D__EMSCRIPTEN__ -fsanitize=address,undefined -fno-omit-frame-pointer \
    "${SRCS[@]}" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -lpthread -o "$work/hub_completo_wgt_san"
  "$work/hub_completo_wgt_san"
else
  "$CC_BIN" "${CFLAGS[@]}" \
    "${SRCS[@]}" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -lpthread -o "$work/hub_completo"
  "$work/hub_completo"
  "$CC_BIN" "${CFLAGS[@]}" -DWAVE_HUB_WGT -D__EMSCRIPTEN__ \
    "${SRCS[@]}" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -lpthread -o "$work/hub_completo_wgt"
  "$work/hub_completo_wgt"
  "$CC_BIN" "${CFLAGS[@]}" -fsanitize=address,undefined -fno-omit-frame-pointer \
    "${SRCS[@]}" "${GC[@]}" "${SDL_C[@]}" "${SDL_L[@]}" -lm -lpthread -o "$work/hub_completo_asan"
  "$work/hub_completo_asan"
fi
