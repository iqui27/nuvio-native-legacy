#!/bin/bash
# Mede a reaplicacao de PROG_MAX registros em um catalogo cheio.
# Uso tipico: bash tests/catprog_bench.sh 2000 6
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-catprog-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O2 -g -std=gnu11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc "${flags[@]}" ${NUVIO_CFLAGS:-} tests/catprog_bench.c src/catalogo.c -o "$work/catprog_bench" -lpthread
"$work/catprog_bench" "${1:-2000}" "${2:-6}"
