#!/bin/bash
# Unit & state-machine tests for Fluxo 10 Lote 1 (normal and SANITIZE=1 ASan+UBSan).
set -euo pipefail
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

# Exercise the app's forwarding step and the Companion wire format without a live socket.
{
  sed -n '/^static void compCopiar(/,/^}/p; /^static int compPediuSala =/,/^}/p' src/app.c
  sed -n '/^static void copiar_str(/,/^}/p; /^static const char \*motivo_seguro(/,/^}/p;
          /^static int celularSala(/,/^}/p; /^int comp_motor_gerar_chamar_json(/,/^}/p; /^int comp_motor_gerar_sala_bilhete_json(/,/^}/p' src/companion.c
} > "$work/convite_player.inc"

# 1. UI state/focus/contracts test (juntosui.c + focus.c + qr.c)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" -I"$work" \
  tests/f10_lote1_core.c src/focus.c src/qr.c src/jsw.c \
  "${sdl_lf[@]}" -lm -o "$work/ui_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/ui_core" | tee "$work/ui.log"
if command -v node >/dev/null; then
  sed -n 's/^BILHETE //p; s/^CONVITE //p' "$work/ui.log" | node tests/f10_lote1_convite.mjs
fi

# 2. Real engine T28b/T39/QR timestamp test (juntos.c + juntosmotor + juntosproto + juntossync + juntosfonte + js)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" -DNV_REC_URL='"http://fixture.invalid"' \
  tests/f10_lote1_motor_core.c tests/nvbackend_stub.c src/juntosmotor.c src/juntosproto.c src/juntossync.c src/juntosfonte.c src/js.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/motor_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/motor_core"

# 3. Streams sheet headless test (F-06, F-07, F-09, F-13)
sflags=("${flags[@]}" -Wno-misleading-indentation -Wno-unused-function -Wno-uninitialized -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then sflags+=(-Wl,-dead_strip); else sflags+=(-Wl,--gc-sections); fi
"$ccbin" "${sflags[@]}" "${sdl_cf[@]}" \
  tests/f10_lote1_streams_core.c src/fontenota.c src/fontefiltro.c src/linguas.c src/badges.c src/limpa.c src/focus.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/streams_core"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/streams_core"

echo "f10_lote1_core: PASS"
