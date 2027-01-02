#!/bin/bash
# "Adiar por 7 dias": prazo, relogio errado, perfil, reabertura, progresso intacto.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-cwadiado-tests"
cc -O1 -g -Wall -Wextra -Isrc -Wno-macro-redefined -Wno-deprecated-declarations src/progresso.c tests/cwadiado.c -o "$out"
"$out"
# Ordem aprovada no menu do cartao, no montar() de verdade (tests/cwadiado_menu.c):
# o app inteiro menos main.c, e ctxmenu.c incluido pelo teste.
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwadiado-menu.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados"
flags=(-O1 -std=gnu11 -ffunction-sections -fdata-sections -Isrc -pthread -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' -w)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wl,-dead_strip)
  jobs=6
else
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a dep_cflags <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a dep_libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${dep_cflags[@]}")
  libs=("${dep_libs[@]}" -ldl -lm -Wl,--gc-sections)
  jobs=6
fi
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/ctxmenu.c) continue;; esac
  echo "$f"
done | xargs -P "$jobs" -I{} sh -c 'f=$1; o=$2/$(echo "$f" | tr / _).o; shift 2; cc "$@" -c "$f" -o "$o"' _ {} "$work" "${flags[@]}"
cc "${flags[@]}" tests/cwadiado_menu.c "$work"/*.o "${libs[@]}" -o "$work/menu"
NUVIO_DADOS="$work/dados" "$work/menu"
