#!/bin/bash
# Capturas da sala nova (juntosplateia.inc). Nao entra na suite.
#   PLATEIA_ART=pasta (fundo.jpg, A23.png, A30.png, A10.png) bash tests/plateia_shot.sh saida [solido]
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plateia-shot.XXXXXX"); export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT
O="build/plateia-objs"
make -s -f tools/native-objects.mk -j "$(getconf _NPROCESSORS_ONLN)" CC=cc OBJDIR="$O" SOURCES="$(ls src/*.c src/dts/*.c | grep -v -e '^src/main.c$' -e '^src/juntos.c$' | tr '\n' ' ')" \
  NATIVE_FLAGS='-O1 -g -w -DNV_LEVE -DNV_SHOT_HOOKS -DNV_REC_URL=\"http://127.0.0.1:1\" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2' >/dev/null
cc $(ls src/*.c src/dts/*.c | grep -v -e '^src/main.c$' -e '^src/juntos.c$' | sed "s#^#$O/#;s#c\$#o#") tests/plateia_shot.c -Isrc -o "$NUVIO_DADOS/shot" -O1 -g -w -DNV_LEVE -DNV_SHOT_HOOKS \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir -p "$1"; "$NUVIO_DADOS/shot" "$@"
