#!/bin/bash
# Imagens do player antes e depois da correcao do alfa em dobro da LG, para o olho: ver
# tests/alfareto_shot.c. Fora da suite (*_shot.sh): janela GL.
#   bash tests/alfareto_shot.sh <pasta de saida>      NV_OBJ=<dir> guarda os objetos
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-alfareto-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
obj="${NV_OBJ:-$tmp/obj}"; mkdir -p "$obj" "$tmp/dados" "$1"
flags="-O1 -w -Isrc -Itests -DNV_ALFA_RETO=1 -DNV_SHOT_HOOKS"; runner=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  runner=(env SDL_VIDEODRIVER=x11 SDL_VIDEO_X11_FORCE_EGL=1 xvfb-run -a -s "-screen 0 1920x1080x24")
fi
if pkg-config --exists libass fribidi; then   # o libass do sistema, para a legenda ASS
  flags+=" -DNV_ASS_LIBASS $(pkg-config --cflags libass fribidi)"; libs+=($(pkg-config --libs libass fribidi))
fi
export flags obj
ls src/*.c src/dts/*.c tests/alfareto_shot.c | grep -v '^src/main.c$' | xargs -P "${J:-4}" -I{} bash -c \
  'o="$obj/$(echo {} | tr / _).o"; [ "$o" -nt {} ] || cc $flags -c {} -o "$o"'
cc "$obj"/*.o -o "$tmp/shot" "${libs[@]}"
HOME="$tmp/dados" NUVIO_DADOS="$tmp/dados" NUVIO_TESTE_DIR="$tmp/dados" ${runner[@]+"${runner[@]}"} "$tmp/shot" "$1"
