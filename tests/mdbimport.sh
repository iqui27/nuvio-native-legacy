#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/mdbimport.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-std=gnu11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all)
if [[ $(uname -s) == Linux ]]; then flags+=(-no-pie); fi
"${CC:-cc}" "${flags[@]}" -Isrc tests/mdbimport.c src/mdbimport.c src/aiojson.c -o "$tmp/teste"
"$tmp/teste"
"${CC:-cc}" "${flags[@]}" -Isrc -pthread tests/mdbprevia.c src/mdbprevia.c \
  src/mdbimport.c src/aiojson.c -o "$tmp/previa"
"$tmp/previa"
