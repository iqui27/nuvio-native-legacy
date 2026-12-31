#!/bin/bash
# Teclado do sistema aberto pela busca chega ao TalkBack com nome (Android TV).
# Compila so as quatro telas; o que elas chamam de fora vira duble gerado.
#   bash tests/ime_rotulo_busca.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ime-rotulo.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
  SOLTA="-Wl,-dead_strip"
else
  CFLAGS="-Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lm -lpthread"
  SOLTA="-Wl,--gc-sections"
fi
falhou=0
for alvo in BUSCA SPOT VOZ ESCOLHA; do
  o="$work/$alvo"
  # shellcheck disable=SC2086
  cc $CFLAGS -O0 -w -ffunction-sections -fdata-sections -DNV_TOUCH_UI "-DALVO_$alvo" \
    -c tests/ime_rotulo_busca.c -o "$o.o"
  # O ligador diz o que falta (formato GNU ou ld64); cada nome vira duble.
  # shellcheck disable=SC2086
  cc "$o.o" "$SOLTA" -o "$o" $LIBS 2>"$o.err" || true
  sed -n -e "s/.*undefined reference to \`\([A-Za-z0-9_]*\)'.*/\1/p" \
         -e 's/^ *"_\([A-Za-z0-9_]*\)", referenced from.*/\1/p' "$o.err" |
    sort -u | sed 's/.*/long &(void) { return 0; }/' >"$o.dubles.c"
  # shellcheck disable=SC2086
  cc -w -c "$o.dubles.c" -o "$o.dubles.o"
  # shellcheck disable=SC2086
  cc "$o.o" "$o.dubles.o" "$SOLTA" -o "$o" $LIBS
  "$o" || falhou=1
done
exit $falhou
