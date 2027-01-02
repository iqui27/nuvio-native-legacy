#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz da compactacao de catalogos pessoais.
#
#   bash tests/srvcat_bench.sh
#   SANITIZE=1 bash tests/srvcat_bench.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-srvcat-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c src/srvcatalogo.c tests/srvcat_bench.c -o "$work/srvcat-bench" -lpthread
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_ANDROID -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c src/srvcatalogo.c tests/srvcat_bench.c -o "$work/srvcat-android" -lpthread
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/catalogo.c src/srvcatalogo.c tests/srvcat_bench.c -o "$work/srvcat-fallback" -lpthread
"$work/srvcat-bench" fuzz
"$work/srvcat-fallback" fallback
if [ "${SANITIZE:-0}" != 1 ]; then
  "$work/srvcat-bench" bench
  "$work/srvcat-android" bench | sed 's/srvcat_bench/srvcat_bench_android/'
else
  "$work/srvcat-bench" bench >/dev/null
fi
echo "srvcat_bench.sh: PASS"
