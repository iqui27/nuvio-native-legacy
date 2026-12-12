#!/bin/bash
# Issue traktcw: "a seguir" de series so do Trakt + selo de serie vista no arranque.
#   bash tests/trakt_cw_vistas.sh
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-traktcw.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-Wl,-dead_strip)
if [[ $(uname -s) == Linux ]]; then flags=(-ffunction-sections -fdata-sections -Wl,--gc-sections -I/usr/include/SDL2); fi
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" src/trakt.c src/metaep.c tests/stub_fichameta.c src/js.c src/metaprov.c tests/trakt_cw_vistas.c \
  tests/prov_rede_stub.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o "$dir/teste" -O1 -g -Wall -Wextra -lpthread
for mode in current missing stale; do
  TRAKT_META="$mode" "$dir/teste" | grep -E 'trakt-cw-vistas|PASS'
done
for pausa in old new e23; do
  TRAKT_PAUSA="$pausa" "$dir/teste" | grep -E 'trakt-cw-vistas|PASS'
done
