#!/bin/bash
# Unit & state-machine tests for Fluxo 10 Lote 1 (normal and SANITIZE=1 ASan+UBSan).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-lote1-core.XXXXXX")
trap 'rm -rf "$work"' EXIT

ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc -DNV_SHOT_HOOKS -Wall -Wextra -Werror -Wno-format-truncation -Wno-deprecated-declarations -Wno-unused-parameter)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

read -r -a sdl_cf <<< "$(pkg-config --cflags sdl2)"
read -r -a sdl_lf <<< "$(pkg-config --libs sdl2)"

# 1. UI state/focus/contracts test (juntosui.c + focus.c + qr.c)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" \
  tests/f10_lote1_core.c src/focus.c src/qr.c \
  "${sdl_lf[@]}" -lm -o "$work/ui_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/ui_core"

# 2. Real engine T28b/T39/QR timestamp test (juntos.c + juntosmotor + juntosproto + juntossync + juntosfonte + js)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" -DNV_REC_URL='"http://fixture.invalid"' \
  tests/f10_lote1_motor_core.c tests/nvbackend_stub.c src/juntosmotor.c src/juntosproto.c src/juntossync.c src/juntosfonte.c src/js.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/motor_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/motor_core"

echo "f10_lote1_core: PASS"
