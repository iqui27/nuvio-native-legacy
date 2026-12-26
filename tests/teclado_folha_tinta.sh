#!/bin/bash
# A letra da tecla em foco no teclado da folha e escura sobre a placa clara.
# Ver tests/teclado_folha_tinta.c.
#
#   bash tests/teclado_folha_tinta.sh
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-teclado-tinta.XXXXXX")
trap 'rm -rf "$D"' EXIT
cc -std=gnu11 -O1 -w -Isrc $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2") \
  tests/teclado_folha_tinta.c -lm -o "$D/teclado-tinta"
"$D/teclado-tinta"
