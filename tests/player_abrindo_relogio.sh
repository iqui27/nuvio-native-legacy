#!/bin/bash
# #1827: o contador do cartao de abertura recomeca a cada abertura. Precisa de
# janela GL (no Linux sem tela, rode com xvfb-run).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-player-abrindo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags="-O0 -w -DNV_SHOT_HOOKS -Isrc"
if [ "$(uname -s)" = Darwin ]; then
  flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
fi
sources=(tests/player_abrindo_relogio.c tests/nav21_network.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/player.c|src/rede.c) continue;; esac
  sources+=("$f")
done
obj="${TMPDIR:-/tmp}/nuvio-abrindo-$(printf '%s\n' "$PWD" "$flags" | cksum | cut -d' ' -f1)"
make -s -f tools/native-objects.mk -j 8 CC=cc OBJDIR="$obj" SOURCES="${sources[*]}" NATIVE_FLAGS="$flags"
objects=("${sources[@]/%.c/.o}")
cc "${objects[@]/#/$obj/}" -o "$dir/test" "${libs[@]}"
NUVIO_DADOS="$dir" NUVIO_TESTE_DIR="$dir" "$dir/test"
