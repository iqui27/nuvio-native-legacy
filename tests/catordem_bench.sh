#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz diferencial da ordem e ocultacao de catalogos da conta.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-catordem-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=refs/remotes/canonical/integracao/2.1
git show "$base_ref:src/catordem.c" > "$work/catordem_base.c"
compile_one() {
  srcf=$1
  out=$2
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -Isrc "$srcf" src/js.c tests/catordem_bench.c -o "$out" -lpthread
}
compile_one "$work/catordem_base.c" "$work/catordem-base"
compile_one src/catordem.c "$work/catordem-novo"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc -Isrc -c src/catordem.c -o "$work/catordem-fallback.o"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Isrc -c tests/catordem_bench.c -o "$work/harness-fallback.o"
cc ${flags[@]+"${flags[@]}"} "$work/catordem-fallback.o" src/js.c "$work/harness-fallback.o" \
  -o "$work/catordem-fallback" -lpthread
fuzz_base=$("$work/catordem-base" fuzz | grep '^catordem fuzz digest=')
fuzz_novo=$("$work/catordem-novo" fuzz | grep '^catordem fuzz digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "catordem fuzz divergiu: $fuzz_base vs $fuzz_novo" >&2
  exit 1
fi
echo "catordem fuzz: PASS ${fuzz_novo##*=}"
"$work/catordem-fallback" fallback >"$work/fallback.out" 2>"$work/fallback.err"
fb_novo=$(grep '^catordem fallback digest=' "$work/fallback.out")
grep -q 'catordem fallback injetadas=[1-9]' "$work/fallback.err" || {
  echo "catordem fallback nao injetou falha de malloc" >&2
  exit 1
}
fb_base=$("$work/catordem-base" fallback | grep '^catordem fallback digest=')
if [ "$fb_base" != "$fb_novo" ]; then
  echo "catordem fallback divergiu: $fb_base vs $fb_novo" >&2
  exit 1
fi
echo "catordem fallback: PASS ${fb_novo##*=}"
if [ "${SANITIZE:-0}" != 1 ]; then
  bbase=$("$work/catordem-base" bench | grep '^digest=')
  bnovo=$("$work/catordem-novo" bench | grep '^digest=')
  digest_base=${bbase%% *}
  digest_novo=${bnovo%% *}
  if [ "$digest_base" != "$digest_novo" ]; then
    echo "catordem bench divergiu: $bbase vs $bnovo" >&2
    exit 1
  fi
  ler_base=$(echo "$bbase" | sed -n 's/.* ler_ms=\([^ ]*\).*/\1/p')
  ler_novo=$(echo "$bnovo" | sed -n 's/.* ler_ms=\([^ ]*\).*/\1/p')
  unir_base=$(echo "$bbase" | sed -n 's/.* unir_ms=\([^ ]*\).*/\1/p')
  unir_novo=$(echo "$bnovo" | sed -n 's/.* unir_ms=\([^ ]*\).*/\1/p')
  oculta_base=$(echo "$bbase" | sed -n 's/.* oculta_ms=\([^ ]*\).*/\1/p')
  oculta_novo=$(echo "$bnovo" | sed -n 's/.* oculta_ms=\([^ ]*\).*/\1/p')
  echo "catordem_bench catord2048: ler=${ler_base}->${ler_novo} ms unir=${unir_base}->${unir_novo} ms oculta2048=${oculta_base}->${oculta_novo} ms $digest_novo"
fi
echo "catordem_bench.sh: PASS"
