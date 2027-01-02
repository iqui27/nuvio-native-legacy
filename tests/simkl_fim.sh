#!/usr/bin/env bash
# An episode just finished and the Simkl library on this TV. Fake network.
set -euo pipefail
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread); fi
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simkl-fim.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Wno-unused-function -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -DSMK_SCR_ESPACO_MS=300 -DSMK_BIB_ACEITE_MS=900 \
  '-DSMK_TESTE_ENTRE()={ extern void simklEntre(void); simklEntre(); }' \
  src/simkl.c src/simklbib.c src/js.c src/traktscrobble.c src/metaep.c tests/simkl_fim.c -o "$tmp/teste" -lpthread -lm
mkdir "$tmp/dados"
SIMKL_TEST_DIR="$tmp/dados" "$tmp/teste"
