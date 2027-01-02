#!/bin/bash
# Ficha da pessoa no Cinema B, as duas pessoas das pranchas. Mac, sem rede.
# Uso: bash tests/filmocb_shot.sh <saida> [scott|gosling]   CINEMAB_ARTES=<pasta fluxo02-estudo-assets>   OBJ=<pasta de objetos>
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?saida}"; mkdir -p "$out"; out="$(cd "$out" && pwd)"
artes="${CINEMAB_ARTES:-/Volumes/Cache - 2/Nuvio/fluxo02-estudo-assets}"
work="${OBJ:-$(mktemp -d "${TMPDIR:-/tmp}/nv-filmocb.XXXXXX")}"
[ -n "${OBJ:-}" ] || trap 'rm -rf "$work"' EXIT
src=(tests/filmocb_pessoa_shot.c)
for f in src/*.c src/dts/*.c; do case "$f" in src/main.c|src/filmo.c|src/filmodados.c) continue;; esac; src+=("$f"); done
flags='-O1 -DAJUSTES_TESTE -DNV_SHOT_HOOKS -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-8}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/test" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
for p in ${2:-scott gosling}; do
  rm -rf "$work/dados"; mkdir "$work/dados"
  mkdir -p "$out/$p"; a=ruptura; [ "$p" = gosling ] && a=blade-runner-2049
  PESSOA=$p CINEMAB_ASSETS="$artes/$a" NUVIO_DADOS="$work/dados" "$work/test" "$out/$p" || exit 1
done
