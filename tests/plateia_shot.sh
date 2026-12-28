#!/bin/bash
# Capturas da sala nova (juntosplateia.inc). Nao entra na suite.
#   PLATEIA_ART=pasta (fundo.jpg, A23.png, A30.png, A10.png) bash tests/plateia_shot.sh saida [solido]
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plateia-shot.XXXXXX"); export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT
O="build/plateia-objs"
if [ "$(uname -s)" = Darwin ]; then
  plat_i=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  plat_l=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  plat_d=()
  run_shot() { "$@"; }
else
  read -r -a plat_i <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a plat_l <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl"
  plat_d=(-DNV_LINUX_DESKTOP)
  if [ "${SDL_VIDEODRIVER:-}" = dummy ]; then unset SDL_VIDEODRIVER; fi
  run_shot() { xvfb-run -a -s "-screen 0 1920x1080x24" "$@"; }
fi
make -s -f tools/native-objects.mk -j "$(getconf _NPROCESSORS_ONLN)" CC=cc OBJDIR="$O" SOURCES="$(ls src/*.c src/dts/*.c | grep -v -e '^src/main.c$' -e '^src/juntos.c$' | tr '\n' ' ')" \
  NATIVE_FLAGS="-O1 -g -w -DNV_LEVE -DNV_SHOT_HOOKS ${plat_i[*]} ${plat_d[*]} "'-DNV_REC_URL=\"http://127.0.0.1:1\"' >/dev/null
cc $(ls src/*.c src/dts/*.c | grep -v -e '^src/main.c$' -e '^src/juntos.c$' | sed "s#^#$O/#;s#c\$#o#") tests/plateia_shot.c -Isrc -o "$NUVIO_DADOS/shot" -O1 -g -w -DNV_LEVE -DNV_SHOT_HOOKS \
  "${plat_d[@]}" "${plat_i[@]}" "${plat_l[@]}"
mkdir -p "$1"; run_shot "$NUVIO_DADOS/shot" "$@"
