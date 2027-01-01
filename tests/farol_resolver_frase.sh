#!/bin/bash
# Frases do cartao na tela do Sense; ver o .c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-resolver-frase.XXXXXX")
trap 'rm -rf "$work"' EXIT
linker=-Wl,--gc-sections
[ "$(uname -s)" = Darwin ] && linker=-Wl,-dead_strip
read -r -a sdl <<< "$(pkg-config --cflags sdl2 2>/dev/null || echo -I/usr/include/SDL2)"
"${CC:-cc}" -std=gnu11 -O1 -g -DRESOLVER_TESTE -Isrc "${sdl[@]}" -ffunction-sections -fdata-sections \
  tests/farol_resolver_frase.c "$linker" -o "$work/t"
"$work/t"
