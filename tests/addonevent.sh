#!/bin/bash
# Eventos Stremio player/library: manifesto, URL exata, chunks, roteamento e GET.
set -euo pipefail
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-addonevent.$$"
trap 'rm -f "$out"' EXIT
cc tests/addonevent.c src/addonevent.c src/js.c src/jsw.c \
  -Isrc ${SDL2_CFLAGS:--I/opt/homebrew/include -I/opt/homebrew/include/SDL2} \
  -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Wno-macro-redefined \
  -Wno-deprecated-declarations -lpthread -o "$out"
"$out"
