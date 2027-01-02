#!/bin/bash
# Mede e fuzza a mescla das listas da conta (watchlist/colecao) no catalogo.
# Uso tipico: bash tests/catmescla_bench.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-catmescla-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O2 -g -std=gnu11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc "${flags[@]}" ${NUVIO_CFLAGS:-} tests/catmescla_bench.c src/catalogo.c -o "$work/catmescla_bench" -lpthread
"$work/catmescla_bench" bench
"$work/catmescla_bench" fuzz
"$work/catmescla_bench" capacidade
cc "${flags[@]}" -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc ${NUVIO_CFLAGS:-} tests/catmescla_bench.c src/catalogo.c -o "$work/catmescla_fallback" -lpthread
"$work/catmescla_fallback" fallback
