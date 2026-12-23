#!/bin/bash
# O Nuvio Sense pede para tocar (Do inicio, Retomar, Tentar de novo) e o
# roteador de app.c atende: ver tests/sense_tocar.c. O app inteiro, em
# janela GL escondida e sem rede; app.c entra pelo proprio teste.
#
#   bash tests/sense_tocar.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sense-tocar.XXXXXX")
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work/dados"
mkdir -p "$NUVIO_DADOS" "$work/obj"
fl=(-O1 -g -Isrc -DNV_SHOT_HOOKS -Wno-deprecated-declarations)
if [ "$(uname -s)" = Darwin ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
elif pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null; then
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=("${lf[@]}" -lz -pthread -lm -ldl)
elif [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null 2>&1; then
  docker run --rm --network none -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 -e HOME=/tmp nuvio-build:2.1 bash tests/sense_tocar.sh
  exit 0
else
  echo "sense_tocar: AVISO - SDL2/SDL2_image/SDL2_ttf/GLES2 ausentes; nao rodou" >&2
  exit 0
fi
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/app.c) continue ;; esac
  printf '%s\0' "$f"
done | OBJ="$work/obj" xargs -0 -P "$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" -I{} \
  bash -c 'f=$1; shift; "${CC:-cc}" "$@" -c "$f" -o "$OBJ/$(echo "$f" | tr / _).o"' _ {} "${fl[@]}"
"${CC:-cc}" "${fl[@]}" tests/sense_tocar.c "$work"/obj/*.o -o "$work/teste" "${libs[@]}"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then
  run=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi
"${run[@]+"${run[@]}"}" "$work/teste"
