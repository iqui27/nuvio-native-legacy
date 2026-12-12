#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homefil-home.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
libs=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip)
else
  flags+=(-Wl,--gc-sections)
  libs+=(-lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a sdl <<< "$(pkg-config --cflags sdl2)"; flags+=("${sdl[@]}"); fi
fi
# Reusa o fixture de layout, sem inicializar SDL/AppKit nem video.
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/fontefalha.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c src/fileiras.c src/homefil.c src/artehero.c src/homem6.c tests/home_tex_duble.c src/cwordem.c src/cwretido.c src/curadoria.c src/buscanorm.c tests/homefil_home.c tests/amigosfil_stub.c src/dados.c tests/home_boundary_stub.c \
  -Isrc -o "$work/test" -O1 -g -ffunction-sections -fdata-sections \
  -DCURADORIA_TESTE -DNV_TEST_DADOS_REAL -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined ${libs[@]+"${libs[@]}"}
for mode in quota watched local repin genres place; do
  mkdir "$work/$mode"
  NUVIO_DADOS="$work/$mode" "$work/test" "$mode"
done
