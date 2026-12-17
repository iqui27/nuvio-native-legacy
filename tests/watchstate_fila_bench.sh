#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz diferencial das cabeças de addon da fila watch_state. O digest
# é conferido contra a base e contra a constante, então a regressão continua
# válida mesmo depois de a otimização integrar.
set -eu
cd "$(dirname "$0")/.."
flags=()
werr=(-Werror)
if cc -Werror -Wformat-truncation -x c /dev/null -fsyntax-only >/dev/null 2>&1; then
  werr+=(-Wno-error=format-truncation)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-watchstate-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=$(git merge-base HEAD origin/integracao/2.1 2>/dev/null || true)
if [ -z "$base_ref" ]; then base_ref=HEAD; fi
git show "$base_ref:src/watchstate.c" > "$work/watchstate_base.c"
compile_one() {
  srcf=$1
  out=$2
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
    -Wno-unused-function -Wno-macro-redefined \
    -Isrc tests/watchstate_fila_bench.c "$srcf" src/js.c src/jsw.c -o "$out"
}
compile_one "$work/watchstate_base.c" "$work/watchstate-base"
compile_one src/watchstate.c "$work/watchstate-novo"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-unused-function -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc -Isrc -c src/watchstate.c -o "$work/watchstate-fallback.o"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-unused-function -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Isrc -c tests/watchstate_fila_bench.c -o "$work/harness-fallback.o"
cc ${flags[@]+"${flags[@]}"} "$work/watchstate-fallback.o" src/js.c src/jsw.c "$work/harness-fallback.o" \
  -o "$work/watchstate-fallback"

fuzz_base=$("$work/watchstate-base" fuzz 2>/dev/null | grep '^watchstate fuzz digest=')
fuzz_novo=$("$work/watchstate-novo" fuzz 2>/dev/null | grep '^watchstate fuzz digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "watchstate fuzz divergiu: $fuzz_base vs $fuzz_novo" >&2
  exit 1
fi
if [ "$fuzz_novo" != "watchstate fuzz digest=32f7eaaa911a19cd" ]; then
  echo "watchstate fuzz digest inesperado: $fuzz_novo" >&2
  exit 1
fi
echo "watchstate fuzz: PASS 32f7eaaa911a19cd"

"$work/watchstate-fallback" fallback >"$work/fallback.out" 2>"$work/fallback.err"
fb_novo=$(grep '^watchstate fallback digest=' "$work/fallback.out")
grep -q 'watchstate fallback injetadas=[1-9]' "$work/fallback.err" || {
  echo "watchstate fallback nao injetou falha de malloc no teto pequeno" >&2
  exit 1
}
fb_base=$("$work/watchstate-base" fallback 2>/dev/null | grep '^watchstate fallback digest=')
if [ "$fb_base" != "$fb_novo" ]; then
  echo "watchstate fallback divergiu: $fb_base vs $fb_novo" >&2
  exit 1
fi
if [ "$fb_novo" != "watchstate fallback digest=b0844363c3e5325b" ]; then
  echo "watchstate fallback digest inesperado: $fb_novo" >&2
  exit 1
fi
echo "watchstate fallback: PASS teto 1024 bytes, digest b0844363c3e5325b"

if [ "${SANITIZE:-0}" != 1 ]; then
  bbase=$("$work/watchstate-base" 2>/dev/null | grep '^digest=')
  bnovo=$("$work/watchstate-novo" 2>/dev/null | grep '^digest=')
  digest_base=${bbase%% *}
  digest_novo=${bnovo%% *}
  if [ "$digest_base" != "$digest_novo" ]; then
    echo "watchstate bench divergiu: $bbase vs $bnovo" >&2
    exit 1
  fi
  if [ "$digest_novo" != "digest=01252a9be5572944" ]; then
    echo "watchstate bench digest inesperado: $digest_novo" >&2
    exit 1
  fi
  prox_base=$(echo "$bbase" | sed -n 's/.* prox128_ms=\([^ ]*\).*/\1/p')
  prox_novo=$(echo "$bnovo" | sed -n 's/.* prox128_ms=\([^ ]*\).*/\1/p')
  hostil_base=$(echo "$bbase" | sed -n 's/.* proxhostil512_ms=\([^ ]*\).*/\1/p')
  hostil_novo=$(echo "$bnovo" | sed -n 's/.* proxhostil512_ms=\([^ ]*\).*/\1/p')
  passo_base=$(echo "$bbase" | sed -n 's/.* passofuturo4096_ms=\([^ ]*\).*/\1/p')
  passo_novo=$(echo "$bnovo" | sed -n 's/.* passofuturo4096_ms=\([^ ]*\).*/\1/p')
  echo "watchstate_bench fila4096: prox128=${prox_base}->${prox_novo} ms prox512hostil=${hostil_base}->${hostil_novo} ms passo=${passo_base}->${passo_novo} ms $digest_novo"
fi
echo "watchstate_fila_bench.sh: PASS"
