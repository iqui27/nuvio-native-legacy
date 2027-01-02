#!/bin/bash
# Fluxo 05 · Lote 6 · V-20/V-20S: harness do Painel de Pausa sobre o player
# real (src/player.c entra por #include no teste), em Vidro e em Solido.
# Uso: tests/fluxo05_lote6_pausa_shot.sh <dir-saida> <assets-do-pencil>
#   NUVIO_SHOT_REDUZIDO=1 reduzido; NUVIO_SHOT_VM14=1 mede a VM14.
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:?saida}; assets=${2:?assets}
mkdir -p "$out"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f05l6p.XXXXXX")
trap 'rm -rf "$work"' EXIT
cflags=(${SHOT_CFLAGS:--O1 -g0} -std=gnu11 -DAJUSTES_TESTE -DNV_SHOT_HOOKS -Isrc -Wno-deprecated-declarations)
if [ "$(uname)" = Darwin ]; then
  cflags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  cflags+=(-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lGLESv2 -lEGL -lz -lm -pthread -ldl)
fi
objs=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c) continue;; esac
  obj="$work/$(echo "$source" | tr / _).o"
  ${CC:-cc} "${cflags[@]}" -w -c "$source" -o "$obj"
  objs+=("$obj")
done
${CC:-cc} "${cflags[@]}" -Wall -Wextra -Wno-format-truncation -Wno-unused-function -c tests/fluxo05_lote6_pausa_shot.c -o "$work/shot.o"
${CC:-cc} "${cflags[@]}" "${objs[@]}" "$work/shot.o" -o "$work/shot" "${libs[@]}"
if [ "$(uname)" != Darwin ]; then
  if [ -z "${DISPLAY:-}" ]; then
    Xvfb :98 -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >"$work/xvfb.log" 2>&1 &
    xvfb=$!; trap 'kill $xvfb 2>/dev/null; rm -rf "$work"' EXIT
    for _ in $(seq 50); do [ -S /tmp/.X11-unix/X98 ] && break; sleep .1; done
    export DISPLAY=:98
  fi
  export LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy XDG_RUNTIME_DIR=${XDG_RUNTIME_DIR:-/tmp}
fi
for mat in vidro solido; do
  d="$work/dados-$mat"; mkdir -p "$d"
  NUVIO_DADOS="$d" NUVIO_TESTE_DIR="$d" NUVIO_SHOT_VIDRO=$([ $mat = vidro ] && echo 1 || echo 0) \
    NUVIO_SHOT_ASSETS="$assets" "$work/shot" "$out"
done
