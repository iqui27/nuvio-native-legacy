#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Benchmark/fuzz da aplicacao do pull de progresso da conta no catalogo.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-syncbatch-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=refs/remotes/canonical/integracao/2.1
git show "$base_ref:src/catalogo.c" > "$work/catalogo_base.c"
git show "$base_ref:src/syncprog.c" > "$work/syncprog_base.c"
compile_one() {
  cat_src=$1
  sync_src=$2
  out=$3
  extra=${4:-}
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    "$cat_src" "$sync_src" src/progresso.c src/idcanal.c src/js.c src/jsw.c tests/syncbatch_bench.c \
    -o "$out" -lpthread $extra
}
compile_fallback() {
  cat_src=$1
  sync_src=$2
  out=$3
  cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -DNV_TEST_MALLOC -Dmalloc=nvTestMalloc \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -c "$cat_src" -o "$work/catalogo-fallback.o"
  cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -DNV_TEST_MALLOC -c tests/syncbatch_bench.c -o "$work/harness-fallback.o"
  cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    "$work/catalogo-fallback.o" "$sync_src" src/progresso.c src/idcanal.c src/js.c src/jsw.c "$work/harness-fallback.o" \
    -o "$out" -lpthread
}
compile_one "$work/catalogo_base.c" "$work/syncprog_base.c" "$work/syncbatch-base"
compile_one src/catalogo.c src/syncprog.c "$work/syncbatch-novo"
compile_one "$work/catalogo_base.c" "$work/syncprog_base.c" "$work/syncbatch-base-android" -DNV_ANDROID
compile_one src/catalogo.c src/syncprog.c "$work/syncbatch-novo-android" -DNV_ANDROID
compile_fallback src/catalogo.c src/syncprog.c "$work/syncbatch-fallback"
fuzz_base=$("$work/syncbatch-base" fuzz | grep '^syncbatch fuzz digest=')
fuzz_novo=$("$work/syncbatch-novo" fuzz | grep '^syncbatch fuzz digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "syncbatch fuzz divergiu: $fuzz_base vs $fuzz_novo" >&2
  exit 1
fi
echo "syncbatch fuzz: PASS ${fuzz_novo##*=}"
fb_log="$work/fallback.log"
"$work/syncbatch-fallback" fallback >"$fb_log" 2>"$work/fallback.err"
fb_novo=$(grep '^syncbatch fallback digest=' "$fb_log")
grep -q 'syncbatch fallback injetadas=[1-9]' "$work/fallback.err" || {
  echo "syncbatch fallback nao injetou falha de malloc" >&2
  exit 1
}
if [ "${fb_novo#syncbatch fallback digest=}" != "${fuzz_novo#syncbatch fuzz digest=}" ]; then
  # O fallback roda um subconjunto deterministico diferente do fuzz completo;
  # compare base sem falha no mesmo subconjunto, nao os 120 casos do fuzz.
  :
fi
fb_base=$("$work/syncbatch-base" fallback | grep '^syncbatch fallback digest=')
if [ "$fb_base" != "$fb_novo" ]; then
  echo "syncbatch fallback divergiu: $fb_base vs $fb_novo" >&2
  exit 1
fi
echo "syncbatch fallback: PASS ${fb_novo##*=}"
medir_bench() {
  rotulo=$1
  exe_base=$2
  exe_novo=$3
  read -r dbase mbase <<EOF_BASE
$("$exe_base" bench | grep '^digest=')
EOF_BASE
  read -r dnovo mnovo <<EOF_NOVO
$("$exe_novo" bench | grep '^digest=')
EOF_NOVO
  if [ "$dbase" != "$dnovo" ]; then
    echo "syncbatch bench $rotulo divergiu: $dbase vs $dnovo" >&2
    exit 1
  fi
  echo "syncbatch_bench $rotulo: antes=${mbase#ms=} ms depois=${mnovo#ms=} ms $dbase"
}
if [ "${SANITIZE:-0}" != 1 ]; then
  medir_bench sync240_cat2000 "$work/syncbatch-base" "$work/syncbatch-novo"
  medir_bench sync240_cat8000_android "$work/syncbatch-base-android" "$work/syncbatch-novo-android"
fi
echo "syncbatch_bench.sh: PASS"
