#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz diferencial do índice do mapa de episódios vistos. O digest é
# conferido contra a base e contra a constante, então a regressão continua
# válida mesmo depois de a otimização integrar.
set -eu
cd "$(dirname "$0")/.."
flags=()
werr=(-Werror)
if cc -Werror -Wformat-truncation -x c /dev/null -fsyntax-only >/dev/null 2>&1; then
  werr+=(-Wno-error=format-truncation)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-vistoep-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=$(git merge-base HEAD origin/integracao/2.1 2>/dev/null || true)
if [ -z "$base_ref" ]; then base_ref=HEAD; fi
git show "$base_ref:src/vistoep.c" > "$work/vistoep_base.c"
compile_one() {
  srcf=$1
  out=$2
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
    -Wno-unused-function -Wno-macro-redefined \
    -Isrc tests/vistoep_bench.c "$srcf" src/js.c -o "$out" -lpthread
}
compile_one "$work/vistoep_base.c" "$work/vistoep-base"
compile_one src/vistoep.c "$work/vistoep-novo"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-unused-function -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc -Isrc -c src/vistoep.c -o "$work/vistoep-fallback.o"
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra ${werr[@]+"${werr[@]}"} \
  -Wno-unused-function -Wno-macro-redefined \
  -DNV_TEST_MALLOC -Isrc -c tests/vistoep_bench.c -o "$work/harness-fallback.o"
cc ${flags[@]+"${flags[@]}"} "$work/vistoep-fallback.o" src/js.c "$work/harness-fallback.o" \
  -o "$work/vistoep-fallback" -lpthread

fuzz_base=$("$work/vistoep-base" fuzz 2>/dev/null | grep '^vistoep fuzz digest=')
fuzz_novo=$("$work/vistoep-novo" fuzz 2>/dev/null | grep '^vistoep fuzz digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "vistoep fuzz divergiu: $fuzz_base vs $fuzz_novo" >&2
  exit 1
fi
if [ "$fuzz_novo" != "vistoep fuzz digest=23d5b528d4a63eae" ]; then
  echo "vistoep fuzz digest inesperado: $fuzz_novo" >&2
  exit 1
fi
echo "vistoep fuzz: PASS 23d5b528d4a63eae"

"$work/vistoep-fallback" fallback >"$work/fallback.out" 2>"$work/fallback.err"
fb_novo=$(grep '^vistoep fallback digest=' "$work/fallback.out")
grep -q 'vistoep fallback injetadas=[1-9]' "$work/fallback.err" || {
  echo "vistoep fallback nao injetou falha de malloc no teto pequeno" >&2
  exit 1
}
fb_base=$("$work/vistoep-base" fallback 2>/dev/null | grep '^vistoep fallback digest=')
if [ "$fb_base" != "$fb_novo" ]; then
  echo "vistoep fallback divergiu: $fb_base vs $fb_novo" >&2
  exit 1
fi
if [ "$fb_novo" != "vistoep fallback digest=bd618c8d4e41e1bc" ]; then
  echo "vistoep fallback digest inesperado: $fb_novo" >&2
  exit 1
fi
echo "vistoep fallback: PASS teto 128 bytes, digest bd618c8d4e41e1bc"

if [ "${SANITIZE:-0}" != 1 ]; then
  bbase=$("$work/vistoep-base" 2>/dev/null | grep '^digest=')
  bnovo=$("$work/vistoep-novo" 2>/dev/null | grep '^digest=')
  digest_base=${bbase%% *}
  digest_novo=${bnovo%% *}
  if [ "$digest_base" != "$digest_novo" ]; then
    echo "vistoep bench divergiu: $bbase vs $bnovo" >&2
    exit 1
  fi
  if [ "$digest_novo" != "digest=397edf2c4f1d8e96" ]; then
    echo "vistoep bench digest inesperado: $digest_novo" >&2
    exit 1
  fi
  fill_base=$(echo "$bbase" | sed -n 's/.* fill100x80_ms=\([^ ]*\).*/\1/p')
  fill_novo=$(echo "$bnovo" | sed -n 's/.* fill100x80_ms=\([^ ]*\).*/\1/p')
  apl_base=$(echo "$bbase" | sed -n 's/.* aplicar80_ms=\([^ ]*\).*/\1/p')
  apl_novo=$(echo "$bnovo" | sed -n 's/.* aplicar80_ms=\([^ ]*\).*/\1/p')
  echo "vistoep_bench mapa8000: fill=${fill_base}->${fill_novo} ms aplicar80=${apl_base}->${apl_novo} ms $digest_novo"
fi
echo "vistoep_bench.sh: PASS"
