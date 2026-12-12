#!/bin/bash
# Journal duravel de escritas recusadas do Diario. Sem SDL/rede.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-diarioflush-tests"
cc ${flags[@]+"${flags[@]}"} -DDIARIO_PEND_RETRY_S=1 \
  src/diario.c src/diarionomes.c src/jsw.c tests/diarioflush.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -pthread
"$out"
