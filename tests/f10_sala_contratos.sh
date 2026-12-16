#!/bin/bash
# Testes de contrato da Onda 1 / Trilha A do Fluxo 10 (Sala L-01..L-13,
# Contagem C-01..C-04, Detalhe D-01 e streams.c M1d) — S0 e S1 (ASan+UBSan).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/dev/shm}/nuvio-f10-sala-contratos.XXXXXX")
trap 'rm -rf "$work"' EXIT

ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g -Isrc -DNV_SHOT_HOOKS -Wall -Wextra -Werror -Wno-format-truncation -Wno-deprecated-declarations -Wno-unused-parameter)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

read -r -a sdl_cf <<< "$(pkg-config --cflags sdl2)"
read -r -a sdl_lf <<< "$(pkg-config --libs sdl2)"

# 1. Contratos completos de src/juntosui_sala.inc (L-01..L-12, C-01..C-04, D-01, M1..M15)
"$ccbin" "${flags[@]}" "${sdl_cf[@]}" \
  tests/f10_sala_contratos.c src/qr.c \
  "${sdl_lf[@]}" -lm -o "$work/sala_contratos"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/sala_contratos"

# 2. Contratos reais de src/streams.c em modoSalaF10 (L-13 1112,31 760x1001, M1d, weak hooks)
sflags=("${flags[@]}" -DF10_TEST_STREAMS_M1D -Wno-misleading-indentation -Wno-unused-function -Wno-uninitialized -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then sflags+=(-Wl,-dead_strip); else sflags+=(-Wl,--gc-sections); fi
"$ccbin" "${sflags[@]}" "${sdl_cf[@]}" \
  tests/f10_sala_contratos.c src/fontenota.c src/fontefiltro.c src/linguas.c src/badges.c src/limpa.c src/focus.c \
  "${sdl_lf[@]}" -lm -pthread -o "$work/streams_m1d"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}" "$work/streams_m1d"

echo "f10_sala_contratos: PASS"
