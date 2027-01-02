#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Compara a ingestao da biblioteca da conta na base e na branch usando o mesmo
# harness e o mesmo fixture de catalogo/conta. Sem rede, SDL ou GLES.
#
#   bash tests/containgest_bench.sh
#   SANITIZE=1 bash tests/containgest_bench.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-containgest-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
base_ref=$(git merge-base HEAD refs/remotes/canonical/integracao/2.1 2>/dev/null || echo HEAD)
git show "$base_ref:src/contalib.c" > "$work/contalib_base.c"
compile_fixture() {
  out=$1
  extra=${2:-}
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    -Dmain=contalib_test_main $extra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -c tests/contalib.c -o "$out"
}
compile_one() {
  src=$1
  out=$2
  fixture=$3
  extra=${4:-}
  cc ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined \
    $extra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    "$src" src/js.c src/vistoep.c tests/containgest_bench.c "$fixture" \
    -o "$out" -lpthread
}
compile_fixture "$work/fixture.o"
compile_fixture "$work/fixture-fallback.o" "-DNV_TEST_MALLOC -Dmalloc=nvTestMalloc"
compile_one "$work/contalib_base.c" "$work/ingest-base" "$work/fixture.o"
compile_one src/contalib.c "$work/ingest-novo" "$work/fixture.o"
compile_one src/contalib.c "$work/ingest-fallback" "$work/fixture-fallback.o" "-DNV_TEST_MALLOC -Dmalloc=nvTestMalloc"
fuzz_base=$("$work/ingest-base" fuzz | grep '^digest=')
fuzz_novo=$("$work/ingest-novo" fuzz | grep '^digest=')
if [ "$fuzz_base" != "$fuzz_novo" ]; then
  echo "containgest fuzz: FAIL base=$fuzz_base novo=$fuzz_novo"
  exit 1
fi
echo "containgest fuzz: PASS $fuzz_novo"
"$work/ingest-fallback" fallback | sed 's/^/containgest /'
if [ "${SANITIZE:-0}" != 1 ]; then
  read -r dbase mbase <<EOF_BASE
$("$work/ingest-base" bench | grep '^digest=')
EOF_BASE
  read -r dnovo mnovo <<EOF_NOVO
$("$work/ingest-novo" bench | grep '^digest=')
EOF_NOVO
  if [ "$dbase" != "$dnovo" ]; then
    echo "containgest bench digest: FAIL base=$dbase novo=$dnovo"
    exit 1
  fi
  echo "containgest_bench bib500_snap2000: antes=${mbase#ms=} ms depois=${mnovo#ms=} ms ${dnovo}"
else
  "$work/ingest-novo" bench >/dev/null
fi
echo "containgest_bench.sh: PASS"
