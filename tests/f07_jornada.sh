#!/bin/bash
# Geometria e D-pad da jornada maleavel. Puro, sem SDL.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp "${TMPDIR:-/tmp}/nuvio-f07-jornada-XXXXXX")"
trap 'rm -f "$out"' EXIT
"${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined tests/f07_jornada.c src/conquista.c -Isrc -lm -o "$out"
"$out"
