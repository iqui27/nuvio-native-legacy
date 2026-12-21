#!/bin/bash
# Search keyboard: pill->field gap at 80/100/130%, the ?!# page and the Arabic
# layout. The app objects build in parallel at -O0.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-teclado.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work"

if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-O0 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  CFLAGS="-O0 -g -Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -lm -lpthread"
fi
export CFLAGS
TRAKT_DEFINE='-DNV_TRAKT_CLIENT_ID="chave-de-teste"'
export TRAKT_DEFINE

ls src/*.c src/dts/*.c | grep -v -E '^src/(main|busca)\.c$' | xargs -P 8 -I{} bash -c \
  'o="$1/$(echo "$2" | tr / _).o"; cc $CFLAGS "$TRAKT_DEFINE" -c "$2" -o "$o"' _ "$work" {}
# Quebra de palavras intencional: CFLAGS/LIBS sao listas de flags por plataforma.
# shellcheck disable=SC2086
cc $CFLAGS "$TRAKT_DEFINE" ${BUSCA_C:+-DBUSCA_C="\"$BUSCA_C\""} ${SO_GAP:+-DSO_GAP} tests/busca_teclado.c "$work"/*.o -o "$work/t" $LIBS
"$work/t"
