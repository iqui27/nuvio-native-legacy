#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homefil-home.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# Reusa o fixture de layout, sem inicializar SDL/AppKit nem video.
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-Wl,-dead_strip)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  libs=(-Wl,--gc-sections -lm -pthread)
fi
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/fontefalha.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c src/fileiras.c src/dados.c src/homefil.c src/artehero.c src/cwordem.c src/cwretido.c src/curadoria.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/homefil_home.c tests/amigosfil_stub.c tests/home_boundary_stub.c \
  -Isrc -o "$work/test" -O1 -g -ffunction-sections -fdata-sections \
  -DCURADORIA_TESTE -DNV_TEST_DADOS_REAL "${cflags[@]}" "${libs[@]}" -Wno-deprecated-declarations
for mode in quota watched local repin genres place; do
  mkdir "$work/$mode"
  NUVIO_DADOS="$work/$mode" "$work/test" "$mode"
done
