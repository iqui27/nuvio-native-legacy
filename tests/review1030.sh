#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-review1030-tests"
cc ${flags[@]+"${flags[@]}"} src/diario.c src/diarionomes.c src/jsw.c tests/review1030.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -lpthread
rc=0
for c in F1 F3 F4 F5 F4DISCO; do
  if "$out" "$c"; then
    echo "$c PASS"
  else
    echo "$c FAIL rc=$?"
    rc=1
  fi
done
if [ "$rc" -ne 0 ]; then echo "review1030: FALHOU"; else echo "review1030: TODOS PASSARAM"; fi
exit "$rc"
