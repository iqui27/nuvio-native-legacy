#!/bin/bash
# Benchmark/diferencial do indice do cache de categorias da Live TV.
#   bash tests/livecat_bench.sh
#   SANITIZE=1 bash tests/livecat_bench.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-livecat-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc src/livecat.c src/dados.c src/js.c tests/livecat.c -Isrc -DNV_REC_URL='"http://rec.test"' \
  -O1 -g -Wall -Wextra -Wno-unused-function -o "$work/livecat-unit"
NUVIO_DADOS="$work/unit" "$work/livecat-unit" | grep -v "^\[dados\]"
NUVIO_DADOS="$work/unit" "$work/livecat-unit" restart | grep -v "^\[dados\]"
cc tests/livecat_bench.c -Isrc -DNV_REC_URL='"http://rec.test"' \
  -O2 -Wall -Wextra -o "$work/livecat-bench"
cc tests/livecat_bench.c -Isrc -DNV_REC_URL='"http://rec.test"' -DLIVECAT_TEST_MALLOC \
  -O1 -g -Wall -Wextra -o "$work/livecat-fallback"
"$work/livecat-bench" fuzz
"$work/livecat-fallback" fallback
if [ "${SANITIZE:-0}" != 1 ]; then
  "$work/livecat-bench" bench
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  cc tests/livecat_bench.c -Isrc -DNV_REC_URL='"http://rec.test"' \
    -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer \
    -o "$work/livecat-asan"
  "$work/livecat-asan" fuzz
  "$work/livecat-asan" bench >/dev/null
fi
echo "livecat_bench.sh: PASS"
