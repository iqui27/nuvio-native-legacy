#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# "Celular de visita" na Busca e no Spotlight (tests/celular_visita.c).
#   bash tests/celular_visita.sh [prefixo-das-capturas]
set -eu
cd "$(dirname "$0")/.."
saida="${1:-}"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-visita-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  CFLAGS="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -lm -lpthread"
fi
# Objetos uma vez (6 por vez, com ccache onde houver): as duas telas so mudam o link.
for source in src/*.c src/dts/*.c; do
  # companionui.c entra por celular_visita_folha.c, com o pareamento de mentira
  case "$source" in src/main.c|src/companionui.c) ;; *) echo "$source" ;; esac
done | xargs -P6 -I{} bash -c 'cc -c "$1" -o "$2/$(basename "${1%.c}").o" -DNV_CEL_TEST_LOOPBACK -Isrc -O1 -w $3' _ {} "$tmp" "$CFLAGS"
# shellcheck disable=SC2086
cc -c tests/celular_visita_folha.c -o "$tmp/folha.o" -Isrc -O1 -g -w $CFLAGS
for tela in busca spotlight; do
  def=""; [ "$tela" = spotlight ] && def="-DSPOT"
  objs=()
  for o in "$tmp"/*.o; do [ "$o" = "$tmp/$tela.o" ] || objs+=("$o"); done
  # shellcheck disable=SC2086
  cc tests/celular_visita.c "${objs[@]}" $def -DNV_CEL_TEST_LOOPBACK -Isrc -o "$tmp/$tela" -O1 -g $CFLAGS $LIBS
  mkdir -p "$tmp/dados-$tela"
  NUVIO_DADOS="$tmp/dados-$tela" SDL_AUDIODRIVER=dummy "$tmp/$tela" ${saida:+"$saida"}
done
