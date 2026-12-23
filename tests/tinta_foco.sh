#!/bin/bash
# O texto sobre o acento le a 4,5:1 em todos os temas. Ver tests/tinta_foco.c.
#
#   bash tests/tinta_foco.sh
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tinta-foco.XXXXXX")
trap 'rm -rf "$D"' EXIT
{ grep -E '^typedef struct .*\} AcentoFixo;' src/ajustes.c
  sed -n '/^static void corDeHex(/,/^}/p' src/ajustes.c
  sed -n '/^static const AcentoFixo TEMA_ACENTO\[\]/,/^};/p' src/ajustes.c
  sed -n '/^static unsigned escolherTintaAcento(/,/^}/p' src/ajustes.c
} > "$D/tinta_ajustes.inc"
cc -std=gnu11 -O1 -w -Isrc -I"$D" $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2") \
  tests/tinta_foco.c src/corviva.c -lm -o "$D/tinta-foco"
"$D/tinta-foco"
