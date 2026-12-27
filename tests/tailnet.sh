#!/bin/bash
# bash tests/tailnet.sh        (a volta com a rede de verdade: tools/tailnet/prova.sh)
set -eu
cd "$(dirname "$0")/.."
b="$(mktemp "${TMPDIR:-/tmp}/nuvio-tailnet.XXXXXX")"; trap 'rm -f "$b"' EXIT
cc -DNV_TESTE_TAILNET tests/tailnet.c src/js.c -Isrc -Itests -o "$b" -O1 -g -fsanitize=address,undefined $(sdl2-config --cflags 2>/dev/null || true) -lpthread -lm
"$b"
