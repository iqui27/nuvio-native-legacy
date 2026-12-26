#!/bin/bash
# Regression for Fluxo 10 invite ordering: HTTP room creation, local queue,
# first authoritative websocket snapshot, then POST /v1/sala/convidar.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-convites-fila.XXXXXX")
trap 'rm -rf "$work"' EXIT
ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
source tests/f10_sdl.sh
if [ "$(uname -s)" = Darwin ]; then
  sdl_lf+=(-Wl,-dead_strip)
else
  sdl_lf+=(-Wl,--gc-sections -lm -pthread)
  flags+=(-DNV_LINUX_DESKTOP)
fi
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" \
  -ffunction-sections -fdata-sections tests/juntos_fluxo.c src/juntosfonte.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c tests/nvbackend_stub.c \
  -DNV_REC_URL='"http://fixture.invalid"' "${sdl_lf[@]}" -o "$work/flow"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/flow"
echo "f10_convites_fila: PASS"
