#!/bin/bash
# Procura por IMDb com indice e acrescimo na folga do bloco (src/catalogo.c):
# mesma resposta da varredura, em todo tipo de troca do catalogo.
#
#   bash tests/catindice.sh              SANITIZE=1 | SANITIZE=thread
set -euo pipefail   # sem pipefail a queda do teste some no grep
cd "$(dirname "$0")/.."
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread) ;;
esac
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-catindice.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wno-deprecated-declarations -Wno-macro-redefined \
  -Isrc src/catalogo.c tests/catindice.c tests/catalogo_boundary_stub.c -o "$work/t" -lpthread
"$work/t" | grep -v '^\[' 
