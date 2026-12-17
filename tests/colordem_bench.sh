#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz diferencial da ordenacao das pastas de colecao. O digest e
# conferido contra a base e contra a constante, entao a regressao continua
# valida mesmo depois de a otimizacao integrar.
set -eu
cd "$(dirname "$0")/.."
flags=()
werr=(-Werror)
if cc -Werror -Wformat-truncation -x c /dev/null -fsyntax-only >/dev/null 2>&1; then
  werr+=(-Wno-error=format-truncation)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-colordem-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=$(git merge-base HEAD origin/integracao/2.1 2>/dev/null || true)
if [ -z "$base_ref" ]; then base_ref=HEAD; fi
git show "$base_ref:src/colecoes.c" > "$work/colecoes_base.c"
compile_one() {
  srcf=$1
  out=$2
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
    -Wno-deprecated-declarations -Wno-macro-redefined \
    -Isrc "$srcf" src/redeurl.c src/js.c tests/colordem_bench.c -o "$out" -lpthread
}
compile_one "$work/colecoes_base.c" "$work/colordem-base"
compile_one src/colecoes.c "$work/colordem-novo"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc -Isrc -c src/colecoes.c -o "$work/colecoes-fallback.o"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Isrc -c tests/colordem_bench.c -o "$work/harness-fallback.o"
cc ${flags[@]+"${flags[@]}"} "$work/colecoes-fallback.o" src/redeurl.c src/js.c "$work/harness-fallback.o" \
  -o "$work/colordem-fallback" -lpthread

fuzz_base=$("$work/colordem-base" fuzz 2>/dev/null | grep '^colordem fuzz digest=')
fuzz_novo=$("$work/colordem-novo" fuzz 2>/dev/null | grep '^colordem fuzz digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "colordem fuzz divergiu: $fuzz_base vs $fuzz_novo" >&2
  exit 1
fi
if [ "$fuzz_novo" != "colordem fuzz digest=ad66e2a03b845cbd" ]; then
  echo "colordem fuzz digest inesperado: $fuzz_novo" >&2
  exit 1
fi
echo "colordem fuzz: PASS ad66e2a03b845cbd"

"$work/colordem-fallback" fallback >"$work/fallback.out" 2>"$work/fallback.err"
fb_novo=$(grep '^colordem fallback digest=' "$work/fallback.out")
grep -q 'colordem fallback injetadas=[1-9]' "$work/fallback.err" || {
  echo "colordem fallback nao injetou falha de malloc no teto pequeno" >&2
  exit 1
}
fb_base=$("$work/colordem-base" fallback 2>/dev/null | grep '^colordem fallback digest=')
if [ "$fb_base" != "$fb_novo" ]; then
  echo "colordem fallback divergiu: $fb_base vs $fb_novo" >&2
  exit 1
fi
if [ "$fb_novo" != "colordem fallback digest=bc0d3a80af0e9018" ]; then
  echo "colordem fallback digest inesperado: $fb_novo" >&2
  exit 1
fi
echo "colordem fallback: PASS teto 4096 bytes, digest bc0d3a80af0e9018"

if [ "${SANITIZE:-0}" != 1 ]; then
  bbase=$("$work/colordem-base" bench 2>/dev/null | grep '^digest=')
  bnovo=$("$work/colordem-novo" bench 2>/dev/null | grep '^digest=')
  digest_base=${bbase%% *}
  digest_novo=${bnovo%% *}
  if [ "$digest_base" != "$digest_novo" ]; then
    echo "colordem bench divergiu: $bbase vs $bnovo" >&2
    exit 1
  fi
  if [ "$digest_novo" != "digest=fbd1435b0dd86bf6" ]; then
    echo "colordem bench digest inesperado: $digest_novo" >&2
    exit 1
  fi
  az_base=$(echo "$bbase" | sed -n 's/.* az2048_ms=\([^ ]*\).*/\1/p')
  az_novo=$(echo "$bnovo" | sed -n 's/.* az2048_ms=\([^ ]*\).*/\1/p')
  ano_base=$(echo "$bbase" | sed -n 's/.* ano2048_ms=\([^ ]*\).*/\1/p')
  ano_novo=$(echo "$bnovo" | sed -n 's/.* ano2048_ms=\([^ ]*\).*/\1/p')
  az300_base=$(echo "$bbase" | sed -n 's/.* az300_ms=\([^ ]*\).*/\1/p')
  az300_novo=$(echo "$bnovo" | sed -n 's/.* az300_ms=\([^ ]*\).*/\1/p')
  echo "colordem_bench col2048: az=${az_base}->${az_novo} ms ano=${ano_base}->${ano_novo} ms az300=${az300_base}->${az300_novo} ms $digest_novo"
fi
echo "colordem_bench.sh: PASS"
