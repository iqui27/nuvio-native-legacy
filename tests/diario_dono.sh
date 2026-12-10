#!/bin/bash
# Teste focado da identidade/preservacao do Diario. Pequeno de proposito para
# rodar com sanitizador sem herdar o limite de desempenho do harness grande.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-diario-dono-tests"
cc ${flags[@]+"${flags[@]}"} src/diario.c src/diarionomes.c src/jsw.c tests/diario_dono.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -lpthread
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-diario-dono-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
export NUVIO_DIARIO_DONO_DADOS="$tmp"
"$out"
