#!/bin/bash
# PR #1102 R3: a pilula «Voltar» por toque nao vaza para Android TV.
#   bash tests/perfis_voltar_toque_android.sh    (SANITIZE=1 liga ASan+UBSan)
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-perfis-voltar-toque.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -DNV_ANDROID -DNV_TOUCH_UI -Wall -Wextra -Wno-deprecated-declarations)
libs=(-lm -pthread)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs+=(-L/opt/homebrew/lib -lSDL2)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2)"
  flags+=("${cf[@]}")
  libs+=("${lf[@]}")
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/perfis_voltar_toque_android.c src/ponteiro.c src/layout.c \
  -o "$dir/teste" "${libs[@]}"
"$dir/teste"
