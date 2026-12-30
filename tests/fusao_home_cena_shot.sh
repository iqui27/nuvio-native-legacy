#!/bin/bash
# A fusao do fundo na Home Dinamica de verdade, sem rede. Grava PNG do pior quadro.
#   bash tests/fusao_home_cena_shot.sh /pasta/de/saida
set -euo pipefail
cd "$(dirname "$0")/.."
saida=$(mkdir -p "$1" && cd "$1" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homelayouts-shot.XXXXXX")
trap 'rm -rf "$work"' EXIT
src=()
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/gfx.c) continue;; esac
  src+=("$f")
done
flags='-O1 -DSDL_GetTicks=cenaTicks -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc $flags -DNV_LAB_FUSAO_CUSTO=1 tests/fusao_home_cena_shot.c "${objects[@]/#/$work/}" -o "$work/prova" \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir "$work/dados"
export NUVIO_DADOS="$work/dados" NV_CENA_DIR="$saida"
"$work/prova" "$work/h" 2
