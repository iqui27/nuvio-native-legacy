#!/bin/bash
# O modelo do social (src/socialvis.c) com o servico de mentira: refaz so quando
# uma entrada muda, e o resultado e o mesmo de refazer sempre.
#
#   bash tests/socialentrada.sh          SANITIZE=1
#   NUVIO_DUMP=1 SOCIALVIS=<copia antiga>/socialvis.c bash tests/socialentrada.sh
set -euo pipefail   # sem pipefail a queda do teste some no grep
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-socialentrada.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work"
cc ${flags[@]+"${flags[@]}"} -O1 -g -w -Isrc -I/opt/homebrew/include -I/usr/include/SDL2 \
  "${SOCIALVIS:-src/socialvis.c}" src/catalogo.c tests/socialentrada.c -o "$work/t" -lpthread
"$work/t" | grep -v '^\[' 
