#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-identity.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = "Darwin" ]; then
  GC=(-ffunction-sections -fdata-sections -Wl,-dead_strip)
  SDL_C=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  GC=(-ffunction-sections -fdata-sections -Wl,--gc-sections)
  SDL_C=($(pkg-config --cflags sdl2 2>/dev/null || true))
fi
if [ "${SANITIZE:-0}" = 1 ]; then GC+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc -O1 -g -pthread -Isrc "${SDL_C[@]}" "${GC[@]}" tests/aiostream_instances.c src/js.c src/addonevent.c src/jsw.c src/watchstate.c src/addonstats.c src/aiostreams.c src/aiojson.c src/fontefalha.c src/stream_parse.c src/cachemarca.c src/dobra.c src/linguas.c src/badges.c src/fontefiltro.c src/idcanal.c src/descoberta.c src/addonmodo.c -o "$work/transport" -lm
"$work/transport"
