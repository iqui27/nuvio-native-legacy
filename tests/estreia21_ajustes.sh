#!/bin/bash
# Exercita a persistência real da TV sem sessão, rede ou diretório do usuário.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-estreia21-ajustes.XXXXXX")
trap 'rm -rf "$work"' EXIT
export TMPDIR="$work" NUVIO_DADOS="$work/dados"
mkdir "$NUVIO_DADOS"

if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wl,-dead_strip)
  if [ "${SANITIZE:-0}" = 1 ] && [ -f /opt/homebrew/lib/libSDL3.dylib ]; then
    # No processo instrumentado, sdl2-compat busca SDL3 ao lado do binário.
    ln -s /opt/homebrew/lib/libSDL3.dylib "$work/libSDL3.dylib"
    libs+=(-lSDL3)
  fi
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -D_GNU_SOURCE"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl"
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  cflags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export UBSAN_OPTIONS=halt_on_error=1
fi

objs=()
if [ -n "${NUVIO_TEST_OBJS:-}" ]; then
  for obj in "$NUVIO_TEST_OBJS"/*.o; do
    case "$obj" in */src_nuvem.c.o|*/nuvem.o) continue;; esac
    objs+=("$obj")
  done
else
  for source in src/*.c src/dts/*.c; do
    case "$source" in src/main.c|src/ajustes.c|src/nuvem.c) continue;; esac
    objs+=("$source")
  done
fi
"${CC:-cc}" -std=gnu11 -O0 -DAJUSTES_TESTE -Isrc -Itests "${cflags[@]}" \
  "${objs[@]}" tests/estreia21_ajustes.c -o "$work/teste" "${libs[@]}"
"$work/teste"
"$work/teste" lento
"$work/teste" offline
"$work/teste" igual
"$work/teste" troca
"$work/teste" implicito
