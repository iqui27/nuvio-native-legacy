#!/bin/bash
# Standalone streams sheet for Fluxo 10 Lote 1 (normal and SANITIZE=1 ASan+UBSan).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-lote1-streams.XXXXXX")
trap 'rm -rf "$work"' EXIT

ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc -DNV_SHOT_HOOKS -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-unused-parameter)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

source tests/f10_sdl.sh

# 3. Streams sheet headless test (F-06, F-07, F-09, F-13)
sflags=("${flags[@]}" -Wno-misleading-indentation -Wno-unused-function -Wno-uninitialized -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then sflags+=(-Wl,-dead_strip); else sflags+=(-Wl,--gc-sections); fi
"$ccbin" "${sflags[@]}" "${sdl_cf[@]}" \
  tests/f10_lote1_streams_core.c src/fontenota.c src/fontefiltro.c src/linguas.c src/badges.c src/limpa.c src/focus.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/streams_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/streams_core" "$@"

echo "f10_lote1_streams: PASS"
