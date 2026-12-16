#!/bin/bash
# Regression for Fluxo 10 invite ordering: HTTP room creation, local queue,
# first authoritative websocket snapshot, then POST /v1/sala/convidar.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-convites-fila.XXXXXX")
trap 'rm -rf "$work"' EXIT
san=()
if [ "${SANITIZE:-0}" = 1 ]; then san+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -Wl,-dead_strip)
else
  inc=(-Isrc $(pkg-config --cflags sdl2))
  libs=($(pkg-config --libs sdl2) -Wl,--gc-sections -lm -pthread)
  san+=(-DNV_LINUX_DESKTOP)
fi
"${CC:-cc}" -std=gnu11 -O1 -g "${san[@]}" "${inc[@]}" \
  -ffunction-sections -fdata-sections tests/juntos_fluxo.c src/juntosfonte.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c tests/nvbackend_stub.c \
  -DNV_REC_URL='"http://fixture.invalid"' "${libs[@]}" -o "$work/flow"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/flow"
echo "f10_convites_fila: PASS"
