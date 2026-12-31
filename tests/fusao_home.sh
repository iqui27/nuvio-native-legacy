#!/bin/bash
# No MacBook, a partir da raiz: TMPDIR=/tmp bash tests/fusao_home.sh
# No aplicativo de laboratorio, acrescente -DNV_LAB_FUSAO_HOME=1 a compilacao
# de src/gfx.c. Para voltar, recompile o objeto sem a opcao e refaca o link.
# Requer RGBA8. Ao trocar anexos do mesmo FBO, chame gfx_tamanho_alvo, mesmo
# sem mudar tamanho. O teste le pixels e nao serve para medir desempenho.
set -euo pipefail
export TMPDIR=/tmp
cd "$(dirname "$0")/.."
work=$(mktemp -d "$TMPDIR/nv-fusao-home.XXXXXX")
trap 'rm -rf "$work"' EXIT
src=(tests/fusao_home.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/gfx.c) continue;; esac
  src+=("$f")
done
flags="-DNV_LAB_FUSAO_HOME=1 -O1 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/prova" -L/opt/homebrew/lib \
  -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
mkdir "$work/dados"
NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados" NUVIO_OPT_OFF="" "$work/prova"
