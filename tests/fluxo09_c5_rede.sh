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
"${CC:-cc}" "${flags[@]}" tests/fluxo09_c5_rede.c src/farolanel.c src/streamfit.c src/vazao.c \
  -Wl,--wrap=gettimeofday -lm -o "$tmp/rede"
"$tmp/rede"
"${CC:-cc}" "${flags[@]}" -DF09_SEM_STREAMFIT tests/fluxo09_c5_rede.c src/farolanel.c -o "$tmp/isolado"
"$tmp/isolado"
