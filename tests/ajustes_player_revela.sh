#!/bin/bash
# Player e Ajustes reais, com perfis temporarios e sem janela.
# NV_DESKTOP_UI=1 exercita o binário desktop, que deve ocultar as duas escolhas.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ajustes-revela.XXXXXX")
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/dados"
sources=()
for src in src/*.c src/dts/*.c; do
  case "$src" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$src")
done
flags=(-std=gnu11 -Isrc -DAJUSTES_TESTE -DNV_TOUCH_UI)
if [ "${NV_DESKTOP_UI:-0}" = 1 ]; then flags+=(-DNV_DESKTOP_UI -DNV_DESKTOP_RELEASE); fi
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  if [ "${NV_DESKTOP_UI:-0}" = 1 ]; then libs+=(src/desktop_mac.m -framework Cocoa -framework QuartzCore -Wl,-dead_strip); fi
else
  flags+=(-D_GNU_SOURCE $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm)
fi
make -j4 -f tools/native-objects.mk OBJDIR="$dir" SOURCES="${sources[*]}" NATIVE_FLAGS="${flags[*]}" >/dev/null
"${CC:-cc}" "${flags[@]}" tests/ajustes_player_revela.c "$dir"/src/*.o "$dir"/src/dts/*.o "${libs[@]}" -o "$dir/teste"
"$dir/teste" "$dir/dados"
