#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Exercita o scheduler real de src/app.c com resolver Stalker bloqueavel.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "$TMPDIR/nuvio-stalker-scheduler.XXXXXX")
trap 'rm -rf "$work"' EXIT
# Como nos testes de playback, descarte as rotas que terminam nos stubs
# foraDoCenario. Uma entrada acidental em qualquer dessas rotas aborta.
cc src/cwordem.c src/cwretido.c src/fonteantecipa.c tests/stalker_scheduler.c -Isrc \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$work/teste" -O1 -g -Wall -Wextra \
  -Wno-deprecated-declarations -ffunction-sections -fdata-sections \
  -Wl,-dead_strip \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz \
  -framework OpenGL -pthread
timeout 5 "$work/teste"
