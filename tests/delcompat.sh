#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-delcompat-tests"
cc src/diario.c src/diarionomes.c src/jsw.c tests/delcompat.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -lpthread
"$out"
