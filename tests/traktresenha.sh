#!/bin/bash
# Corpo e contagem de palavras da resenha do Trakt (Cinema B, CB-14c). Sem rede.
set -eu
cd "$(dirname "$0")/.."
OUT="${TMPDIR:-/tmp}/traktresenha"
mkdir -p "$OUT"
cc -O1 -g -Wall -Wextra -Isrc src/traktresenha.c src/jsw.c tests/traktresenha.c -o "$OUT/traktresenha"
"$OUT/traktresenha"
