#!/bin/bash
# A fila do alto de Ajustes nunca passa por baixo da ilha (filme guardado, idiomas longos).
# Janela GL local e dados temporarios. Com um argumento grava <arg>-*.png.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-alto.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a flags <<< "-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -lEGL -pthread -lm -ldl"
fi
obj="${TMPDIR:-/tmp}/nuvio-alto-obj"; mkdir -p "$obj"
objs=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  o="$obj/$(echo "$source" | tr / _).o"; objs+=("$o")
  if [ ! -f "$o" ] || [ "$source" -nt "$o" ]; then
    cc -std=gnu11 -DNV_SHOT_HOOKS -DNV_TOUCH_UI -DAJUSTES_TESTE -O1 -w -Isrc "${flags[@]}" -c "$source" -o "$o" &
    while [ "$(jobs -rp | wc -l)" -ge 8 ]; do sleep 0.05; done
  fi
done
wait
cc -std=gnu11 -DNV_SHOT_HOOKS -DNV_TOUCH_UI -DAJUSTES_TESTE -O1 -w -Isrc "${flags[@]}" tests/ajustes_alto_ilha.c "${objs[@]}" -o "$work/test" "${libs[@]}"
export NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados" LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}" SDL_AUDIODRIVER=dummy
mkdir -p "$NUVIO_DADOS"
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then
  SDL_VIDEODRIVER=x11 xvfb-run -a -s "-screen 0 1920x1080x24" "$work/test" "$@"
else "$work/test" "$@"; fi
