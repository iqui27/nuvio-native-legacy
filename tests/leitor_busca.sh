#!/bin/bash
# Barra da Busca para o leitor de tela: ponte pura e camadas por cima, sem JNI
# nem janela.
#   bash tests/leitor_busca.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-leitor-busca.XXXXXX")
trap 'rm -rf "$work"' EXIT
read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc src/leitor_busca.c tests/leitor_busca.c -Isrc -o "$work/t" "${sdl[@]}" -O1 -g \
  -Wall -Wextra -Werror ${flags[@]+"${flags[@]}"}
"$work/t"
python3 tests/leitor_busca_frente.py "$work/frente.c"
cc "$work/frente.c" -o "$work/frente" -O1 -g ${flags[@]+"${flags[@]}"}
"$work/frente"
