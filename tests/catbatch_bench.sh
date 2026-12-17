#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz da aplicacao em lote das marcas de Salvos e da conta.
#
#   bash tests/catbatch_bench.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-catbatch-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
out="$work/catbatch-bench"
outandroid="$work/catbatch-android"
outfb="$work/catbatch-fallback"
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c tests/catbatch_bench.c -o "$out" -lpthread
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_ANDROID -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c tests/catbatch_bench.c -o "$outandroid" -lpthread
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c tests/catbatch_bench.c -o "$outfb" -lpthread
"$out" fuzz
"$out" identidade
"$outfb" fallback
if [ "${SANITIZE:-0}" != 1 ]; then
  "$out" bench
  "$outandroid" bench | sed 's/catbatch_bench/catbatch_bench_android/'
fi
echo "catbatch_bench.sh: PASS"
