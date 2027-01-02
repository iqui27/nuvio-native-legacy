#!/bin/bash
# Mede a mescla estavel de episodios longos (descoberta.c).
# Uso tipico: bash tests/epmerge_bench.sh 4650 5
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-epmerge-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O2 -g -std=gnu11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc "${flags[@]}" ${NUVIO_CFLAGS:-} src/catalogo.c src/cwordem.c tests/epmerge_bench.c tests/discovery_boundary_stub.c src/cotacat.c \
  src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
  -o "$work/epmerge_bench" -lpthread
"$work/epmerge_bench" "${1:-4650}" "${2:-5}"
