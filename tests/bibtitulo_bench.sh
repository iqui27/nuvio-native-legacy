#!/bin/bash
# Mede a ordenacao estavel A-Z da Biblioteca (ordemtitulo.h).
# Uso tipico: bash tests/bibtitulo_bench.sh 6000 3
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-bibtitulo-bench.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O2 -g -std=gnu11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc "${flags[@]}" ${NUVIO_CFLAGS:-} src/buscanorm.c tests/bibtitulo_bench.c -o "$work/bibtitulo_bench"
"$work/bibtitulo_bench" "${1:-6000}" "${2:-3}"
