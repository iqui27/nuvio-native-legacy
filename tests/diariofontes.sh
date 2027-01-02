#!/bin/bash
# Fontes locais do Diario. Sem SDL/rede: catalogo, conta e sinais sao dubles.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-diariofontes-tests"
cc ${flags[@]+"${flags[@]}"} -DDIARIOFONTES_CONTA_RETRY_S=1 -DDIARIOFONTES_PLAYER_RETRY_S=1 \
  src/diario.c src/diarionomes.c src/jsw.c src/diariofontes.c tests/diariofontes.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -pthread
"$out"
