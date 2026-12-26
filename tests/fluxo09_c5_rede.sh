#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fluxo09-c5-rede.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
flags=(-std=gnu11 -O1 -g -Wall -Wextra -Werror -pthread -Isrc)
if [[ ${SANITIZE:-1} != 0 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
export UBSAN_OPTIONS="halt_on_error=1${UBSAN_OPTIONS:+:$UBSAN_OPTIONS}"
# O ld do macOS não implementa --wrap. Use o mesmo relógio de teste na compilação.
clock_flag=-Wl,--wrap=gettimeofday
if [[ $(uname -s) == Darwin ]]; then clock_flag=-Dgettimeofday=__wrap_gettimeofday; fi
"${CC:-cc}" "${flags[@]}" tests/fluxo09_c5_rede.c src/farolanel.c src/streamfit.c src/vazao.c \
  "$clock_flag" -lm -o "$tmp/rede"
"$tmp/rede"
"${CC:-cc}" "${flags[@]}" -DF09_SEM_STREAMFIT tests/fluxo09_c5_rede.c src/farolanel.c -o "$tmp/isolado"
"$tmp/isolado"
