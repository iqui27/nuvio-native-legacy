#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-player-recuperacao.XXXXXX")
trap 'rm -rf "$dir"' EXIT
# "controle" exercita o despacho real de teclas e o decoder simulado. O
# teste padrao continua pequeno, inclusive para ASan/UBSan sem o SDL.
if [ "${1:-}" = controle ]; then
  flags="-O0 -w -DNV_SHOT_HOOKS -Isrc"
  if [ "$(uname -s)" = Darwin ]; then
    flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
    libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  else
    flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
    read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  fi
  sources=(tests/player_recuperacao_controle.c tests/nav21_network.c)
  for f in src/*.c src/dts/*.c; do
    case "$f" in src/main.c|src/player.c|src/rede.c) continue;; esac
    sources+=("$f")
  done
  obj="${TMPDIR:-/tmp}/nuvio-recuperacao-$(printf '%s\n' "$PWD" "$flags" | cksum | cut -d' ' -f1)"
  make -s -f tools/native-objects.mk -j 5 CC=cc OBJDIR="$obj" SOURCES="${sources[*]}" NATIVE_FLAGS="$flags"
  objects=("${sources[@]/%.c/.o}")
  cc "${objects[@]/#/$obj/}" -o "$dir/test" "${libs[@]}"
  NUVIO_DADOS="$dir" NUVIO_TESTE_DIR="$dir" "$dir/test"
  exit 0
fi
flags=(-O1 -std=gnu11 -g -Isrc -ffunction-sections -fdata-sections -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
  flags+=(-DNV_LINUX_DESKTOP "${sdl[@]}")
  linker=(-Wl,--gc-sections)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/player_recuperacao.c src/plrui.c "${linker[@]}" -lm -o "$dir/test"
"$dir/test"
