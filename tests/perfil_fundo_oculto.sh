#!/bin/bash
# Prova nativa da cena estavel do Perfil: o fundo social coberto pela arte
# fullscreen sai byte-identico quando omitido e custa uma tela de blend.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-perfil-fundo-oculto.XXXXXX")
trap 'rm -rf "$work"' EXIT

src=(tests/perfil_fundo_oculto.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/perfil.c) continue;; esac
  src+=("$f")
done

if pkg-config --exists sdl2 SDL2_image SDL2_ttf gl zlib 2>/dev/null; then
  flags="-O2 -w -Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf gl zlib)"
  libs="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf gl zlib) -lm -lpthread -ldl"
else
  flags="-O1 -w -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  libs="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -lm -lpthread"
fi

make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
# O teste inclui src/perfil.c diretamente; por isso src/perfil.c ficou fora da lista.
cc ${objects[@]/#/$work/} -o "$work/test" $libs
mkdir "$work/dados"
NUVIO_DADOS="$work/dados" NUVIO_TESTE_DIR="$work/dados" "$work/test"
