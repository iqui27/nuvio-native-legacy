#!/bin/bash
# Quem le o progresso nao espera o disco, e o ponto adiado chega inteiro e em ordem.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/nuvio-progresso-disco.XXXXXX")
trap 'rm -f "$out"' EXIT
flags=(-O1 -g -Wall -Wextra -Isrc)
[ "${SANITIZE:-0}" = 0 ] || flags+=(-fsanitize="$SANITIZE" -fno-omit-frame-pointer)
cc "${flags[@]}" ${EXTRA:-} src/progresso.c tests/progresso_disco.c -lm -pthread -o "$out"
"$out"
