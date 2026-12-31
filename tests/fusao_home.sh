#!/bin/bash
# Fundo da Home e arte numa passada contra as passadas separadas (pico 2, alfa igual).
#   bash tests/fusao_home.sh
# A 2a rodada desliga a escolha (NUVIO_OPT_OFF=fusaosel) e tem de reproduzir o defeito.
# O teste le pixels e nao serve para medir desempenho (ver tests/fusao_custo.sh).
# FUSAO_BASE=/caminho/gfx.c: roda contra um gfx.c anterior a escolha (deve dar FAIL).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-fusao-home.XXXXXX")
trap 'rm -rf "$work"' EXIT
prova=tests/fusao_home.c
if [ -n "${FUSAO_BASE:-}" ]; then   # o teste inclui "../src/gfx.c": uma copia ao lado da base
  mkdir -p "$work/src" "$work/tests"
  cp src/*.h src/*.inc "$work/src/"; cp "$FUSAO_BASE" "$work/src/gfx.c"; cp tests/fusao_home.c "$work/tests/"
  prova="$work/tests/fusao_home.c"
fi
src=()
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/gfx.c) continue;; esac
  src+=("$f")
done
flags="-O1 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc $flags $([ -n "${FUSAO_BASE:-}" ] && echo -DFUSAO_BASE || echo -DNV_LAB_FUSAO_CUSTO=1) "$prova" "${objects[@]/#/$work/}" -o "$work/prova" -L/opt/homebrew/lib \
  -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir "$work/dados"
export NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados"
NUVIO_OPT_OFF="" "$work/prova"
[ -n "${FUSAO_BASE:-}" ] || NUVIO_OPT_OFF="fusaosel" "$work/prova" antiga
