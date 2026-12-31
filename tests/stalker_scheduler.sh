#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Exercita o scheduler real de src/app.c com resolver Stalker bloqueavel.
set -eu
cd "$(dirname "$0")/.."
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
if [ "$(uname -s)" = Darwin ]; then gl=(-framework OpenGL); else gl=(-lGL); fi
dir=$(mktemp -d "$TMPDIR/nuvio-stalker-scheduler.XXXXXX")
trap 'rm -rf "$dir"' EXIT
# Com -O1 o Clang enxerga as saídas que abortam na fixture. Assim o linker
# pode eliminar as telas de VOD e do mini player que o scheduler não abre.
"${CC:-clang}" src/cwordem.c src/cwretido.c src/fonteantecipa.c tests/stalker_scheduler.c -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$dir/teste" -O1 -g0 -Wall -Wextra \
  -Wno-deprecated-declarations -ffunction-sections -fdata-sections \
  "$gc" \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz \
  "${gl[@]}" -pthread -lm
timeout 5 "$dir/teste"
