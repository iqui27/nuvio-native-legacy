#!/bin/bash
# Simkl -> Diario (diariosimkl.c). Sem rede, sem SDL: dados/perfis/rede/simklauth sao dubles.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-diariosimkl-tests"
cc ${flags[@]+"${flags[@]}"} src/diario.c src/diarionomes.c src/jsw.c src/js.c tests/diariosimkl.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -pthread
"$out"
