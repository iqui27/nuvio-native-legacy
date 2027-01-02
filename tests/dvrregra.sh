#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/nuvio-dvrregra.XXXXXX"); trap 'rm -f "$out"' EXIT
cc -std=gnu11 -D_GNU_SOURCE -Isrc $(sdl2-config --cflags) -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/dvrregra.c src/dvrregra.c src/esportes_parse.c src/js.c src/buscanorm.c -lm -o "$out"
ASAN_OPTIONS=detect_leaks=0 "$out"
