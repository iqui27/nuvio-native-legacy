#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# TASK-258: js_int satura numero hostil de JSON externo — sem float-cast-overflow (UBSan).
#   bash tests/js_int_sat.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/js_int_sat.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-jsint.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
cc -O1 -g -std=gnu11 -w -Isrc -I/opt/homebrew/include \
  tests/js_int_sat.c src/js.c -lz -lm -lpthread \
  "${flags[@]}" -o "$DIR/teste"
export ASAN_OPTIONS=detect_leaks=0
"$DIR/teste"

# Também exercite os consumidores dos números recebidos por WebSocket, sem SDL.
cc -O1 -g -std=gnu11 -Isrc -DCOMP_MOTOR_PURO -DTESTE_MOTOR \
  tests/companion.c src/companion.c src/js.c src/jsw.c \
  "${flags[@]}" -lm -o "$DIR/companion"
"$DIR/companion"
cc -O1 -g -std=gnu11 -Isrc -DGRUPO_MOTOR_PURO \
  tests/grupo_onda5.c src/grupo.c src/js.c src/jsw.c \
  "${flags[@]}" -lm -o "$DIR/grupo"
"$DIR/grupo"
