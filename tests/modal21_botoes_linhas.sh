#!/bin/bash
# As opcoes de voto nunca saem do modal. Ver tests/modal21_botoes_linhas.c.
#
#   bash tests/modal21_botoes_linhas.sh
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-botoes-linhas.XXXXXX")
trap 'rm -rf "$D"' EXIT
cc -std=gnu11 -O1 -w -Isrc $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2") \
  tests/modal21_botoes_linhas.c -lm -o "$D/botoes-linhas"
"$D/botoes-linhas"
