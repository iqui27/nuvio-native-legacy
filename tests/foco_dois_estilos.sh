#!/bin/bash
# Contraste do texto nos dois focos do player da TV. Ver tests/foco_dois_estilos.c.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-foco2.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/foco_dois_estilos.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -std=gnu11 -Wall -framework OpenGL -o "$work/t" -lm
"$work/t"
