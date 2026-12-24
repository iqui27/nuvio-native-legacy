#!/bin/bash
# A margem branca do QR da Home vazia (quatro modulos). Sem janela, rede ou conta.
set -eu
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
bin=$(mktemp "$TMPDIR/homevazio-qr.XXXXXX")
trap 'rm -f "$bin"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  read -r -a flags <<< "$(pkg-config --cflags sdl2 SDL2_ttf glesv2)"
fi
"${CC:-cc}" -std=gnu11 -O1 -g -Isrc "${flags[@]}" -Wall -Wno-deprecated-declarations -Wno-macro-redefined \
  tests/homevazio_qr.c src/qr.c -o "$bin" -lm
"$bin"
