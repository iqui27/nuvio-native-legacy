#!/bin/bash
# Pessoas do TMDB que falham depois dos titulos (tests/spotpessoa_falha.c).
set -euo pipefail
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-spotpessoa-falha.XXXXXXXX")
trap 'rm -f "$bin"' EXIT
"${CC:-cc}" "${SPOTPESSOA_SOURCE:-src/spotpessoa.c}" src/buscanorm.c src/js.c tests/spotpessoa_falha.c \
  -Isrc -o "$bin" -O1 -g -D_GNU_SOURCE -pthread -lm
"$bin"
