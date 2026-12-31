#!/bin/bash
# Alvos do vidro sob demanda: memoria menor na Home e zero pixel diferente.
# Precisa de janela GL (Mac); nada de TV nem rede.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-gfx-vidro-alvos.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ]; then sources+=("$source"); fi
done
cc "${sources[@]}" tests/gfx_vidro_alvos.c -Isrc -o "$tmp/teste" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined 2>"$tmp/cc.log" || { cat "$tmp/cc.log"; exit 1; }
mkdir -p "$tmp/dados"
r=0
NUVIO_DADOS="$tmp/dados" NUVIO_OPT_OFF=vidpreguica "$tmp/teste" "$tmp/antes.rgba" || r=1
NUVIO_DADOS="$tmp/dados" NUVIO_OPT_OFF= "$tmp/teste" "$tmp/depois.rgba" || r=1
if cmp "$tmp/antes.rgba" "$tmp/depois.rgba"; then
  echo "PASS: $(wc -c < "$tmp/depois.rgba" | tr -d ' ') bytes de quadros identicos"
else
  echo "FAIL: quadros diferem"; r=1
fi
exit $r
