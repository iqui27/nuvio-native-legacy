#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ]; then sources+=("$source"); fi
done
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} "${sources[@]}" tests/player_regression.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-player-tests \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
# O ASan no macOS restringe a busca da SDL3 carregada pelo sdl2-compat.
if [ "${SANITIZE:-0}" = 1 ] && [ -f /opt/homebrew/lib/libSDL3.dylib ]; then
  export DYLD_FALLBACK_LIBRARY_PATH="${DYLD_FALLBACK_LIBRARY_PATH:-/usr/local/lib:/usr/lib}:/opt/homebrew/lib"
fi
${TMPDIR:-/tmp}/nuvio-player-tests "$@"
