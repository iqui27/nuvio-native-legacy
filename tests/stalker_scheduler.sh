#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Exercita o scheduler real de src/app.c com resolver Stalker bloqueavel.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "$TMPDIR/nuvio-stalker-scheduler.XXXXXX")
trap 'rm -rf "$dir"' EXIT
# Com -O1 o Clang enxerga as saídas que abortam na fixture. Assim o linker
# pode eliminar as telas de VOD e do mini player que o scheduler não abre.
cc src/cwordem.c src/cwretido.c src/fonteantecipa.c tests/stalker_scheduler.c -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$dir/teste" -O1 -g0 -Wall -Wextra \
  -Wno-deprecated-declarations -ffunction-sections -fdata-sections \
  -Wl,-dead_strip \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz \
  -framework OpenGL -pthread
timeout 5 "$dir/teste"
