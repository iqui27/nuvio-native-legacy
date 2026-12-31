#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-idtmdb.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -O1 -g -pthread -Isrc -ffunction-sections -fdata-sections
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
# A chave de descoberta.c, de mentira: outra unidade, por cima da definicao fraca.
echo 'const char *idtt_chave(void) { return "chave-de-teste"; }' > "$work/chave.c"
cc "${flags[@]}" tests/fontes_id_tmdb.c "$work/chave.c" src/js.c src/addonevent.c src/jsw.c src/watchstate.c \
  src/addonstats.c src/addonmodo.c src/fontefalha.c src/idcanal.c -o "$work/test"
"$work/test"
