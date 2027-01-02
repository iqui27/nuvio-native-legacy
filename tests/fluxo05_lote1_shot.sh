#!/bin/bash
# Fluxo 05 · Lote 1: harness dos 15 estados da secao G, em Vidro e em Solido.
# Uso: tests/fluxo05_lote1_shot.sh <dir-saida> [arte-de-fundo.jpg]
# Linux: precisa de SDL2, SDL2_image, SDL2_ttf, GL e um X (xvfb-run).
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:?saida}; fundo=${2:-}
mkdir -p "$out/vidro" "$out/solido"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f05l1.XXXXXX")
trap 'rm -rf "$work"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guiav5ui.c|src/guia.c|src/perfis.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname)" = Darwin ]; then
  cc "${sources[@]}" tests/fluxo05_lote1_shot.c -Isrc -o "$work/shot" -O1 -g \
    -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wno-deprecated-declarations
  run=()
else
  cc -DNV_LINUX_DESKTOP "${sources[@]}" tests/fluxo05_lote1_shot.c -Isrc -o "$work/shot" -O1 -g \
    $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -lGLESv2 -lz -lm -pthread -ldl -Wno-deprecated-declarations
  # O mesmo arranque do cap.py: Xvfb com GLX e Mesa por software.
  if [ -z "${DISPLAY:-}" ]; then
    Xvfb :99 -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >"$work/xvfb.log" 2>&1 &
    xvfb=$!; trap 'kill $xvfb 2>/dev/null; rm -rf "$work"' EXIT
    for _ in $(seq 50); do [ -S /tmp/.X11-unix/X99 ] && break; sleep .1; done
    export DISPLAY=:99
  fi
  export LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy XDG_RUNTIME_DIR=${XDG_RUNTIME_DIR:-/tmp}
  run=()
fi
for mat in vidro solido; do
  d="$work/dados-$mat"; mkdir -p "$d"
  NUVIO_DADOS="$d" NUVIO_SHOT_VIDRO=$([ $mat = vidro ] && echo 1 || echo 0) NUVIO_SHOT_FUNDO="$fundo" \
    ${run[@]+"${run[@]}"} "$work/shot" "$out/$mat"
done
