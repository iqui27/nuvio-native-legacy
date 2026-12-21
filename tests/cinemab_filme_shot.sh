#!/bin/bash
# Captura de todas as secoes do Cinema B (filme). Mac, sem rede.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mkdir -p "${1:-/Volumes/Cache - 2/nuvio-fotos/cinema-b-filme}" && cd "${1:-/Volumes/Cache - 2/nuvio-fotos/cinema-b-filme}" && pwd)"
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-cadencia.XXXXXX")
trap 'rm -rf "$work"' EXIT
src=(tests/cinemab_filme_shot.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/detail.c) continue;; esac
  src+=("$f")
done
flags='-O1 -DNV_SHOT_HOOKS -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/test" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir "$work/dados"
CINEMAB_ASSETS="${CINEMAB_ASSETS:-/Volumes/Cache - 2/Nuvio/fluxo02-estudo-assets/blade-runner-2049}" NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados" "$work/test" "$out"
