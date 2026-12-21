#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-perf-tv.XXXXXX")
# O Bash 3.2 pode chamar EXIT com status zero ao abortar por uma variável ausente.
concluiu=0
trap 'rm -rf "$tmp"; [[ $concluiu == 1 ]] || exit 1' EXIT
if [[ ! -f src/perftv.h ]]; then
  echo 'FAIL: perf-tv formatter/aggregator missing' >&2
  exit 1
fi
flags=(-std=c11 -Wall -Wextra -Werror -Isrc -I/opt/homebrew/include)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
"${CC:-cc}" "${flags[@]}" \
  src/fpscena.c src/perftv.c tests/perf_tv.c -lm -o "$tmp/perf-tv"
"$tmp/perf-tv"
python3 tests/perf_tv_tools.py
concluiu=1
