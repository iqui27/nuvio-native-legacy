#!/bin/bash
# Contratos do Player do Fluxo 10 (Onda 1 Trilha B: P-01..P-23) - S0 normal e S1 ASan+UBSan.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f10-player-contratos.XXXXXX")
trap 'rm -rf "$work"' EXIT

ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc -Wall -Wextra -Werror -Wno-format-truncation -Wno-deprecated-declarations -Wno-unused-parameter)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

read -r -a sdl_cf <<< "$(pkg-config --cflags sdl2)"
read -r -a sdl_lf <<< "$(pkg-config --libs sdl2)"

gc_flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  gc_flags+=(-Wl,-dead_strip)
else
  gc_flags+=(-Wl,--gc-sections)
fi

export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}"
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS"

# 1. src/juntosui_player.inc + motor real (juntosmotor, juntosproto, juntossync, js)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" -DF10_TEST_UI \
  tests/f10_player_contratos.c src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c \
  "${sdl_lf[@]}" -lm -o "$work/f10_player_ui"
"$work/f10_player_ui"

# 2. src/player.c hooks reais (P-13 retorno de membro, foco por ID, P-18 Reagir, cancelar foco)
"$ccbin" "${flags[@]}" -Wno-unused-function -Wno-misleading-indentation -Wno-uninitialized "${gc_flags[@]}" "${sdl_cf[@]}" -DF10_TEST_PLAYER \
  tests/f10_player_contratos.c \
  "${sdl_lf[@]}" -lm -o "$work/f10_player_hooks"
"$work/f10_player_hooks"

# 3. src/travaui.c hook P-23 T41 (540,276 . 840x529, 3 acoes 66 px, licenca)
"$ccbin" "${flags[@]}" -Wno-unused-function "${sdl_cf[@]}" -DF10_TEST_TRAVA \
  tests/f10_player_contratos.c src/travaui.c src/trava.c src/dados.c src/js.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/f10_player_trava"
"$work/f10_player_trava"

echo "f10_player_contratos: PASS"
