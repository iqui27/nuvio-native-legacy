#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz da contagem de titulos mantidos no snapshot da biblioteca da
# conta. Sem rede, SDL ou GLES: usa os dubles de catalogo/conta de
# tests/contalib.c com o main renomeado.
#
#   bash tests/contakeep_bench.sh
#   SANITIZE=1 bash tests/contakeep_bench.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-contakeep-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -Dmain=contalib_test_main -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -c tests/contalib.c -o "$work/contalib-fixture.o"
cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/contalib.c src/js.c src/vistoep.c tests/contakeep_bench.c "$work/contalib-fixture.o" \
  -o "$work/contakeep-bench" -lpthread
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -Dmain=contalib_test_main -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -c tests/contalib.c -o "$work/contalib-fixture-fallback.o"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  src/contalib.c src/js.c src/vistoep.c tests/contakeep_bench.c "$work/contalib-fixture-fallback.o" \
  -o "$work/contakeep-fallback" -lpthread
"$work/contakeep-bench" fuzz
"$work/contakeep-fallback" fallback
if [ "${SANITIZE:-0}" != 1 ]; then
  "$work/contakeep-bench" bench
else
  "$work/contakeep-bench" bench >/dev/null
fi
echo "contakeep_bench.sh: PASS"
