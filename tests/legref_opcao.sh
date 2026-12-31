#!/bin/bash
# Modo so indice do legref como opcao POR PEDIDO. Sem fixtures.
#   bash tests/legref_opcao.sh     SANITIZE=1 (ASan/UBSan) ou SANITIZE=thread
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nv-legref-opc.XXXXXX"); trap 'rm -rf "$D"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
elif [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} -Isrc -O1 -g -Wall -Wextra src/legref.c src/legenda.c src/asssinais.c src/assrender.c src/assperf.c src/asspeso.c src/assfios.c \
  tests/legref_opcao.c -pthread -lm -o "$D/t"
"$D/t"
echo "legref_opcao ok"
