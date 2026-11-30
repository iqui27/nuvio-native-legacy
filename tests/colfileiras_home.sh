#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -DNV_SHOT_HOOKS -DNV_TEST_DADOS_REAL -Isrc -pthread -ffunction-sections -fdata-sections -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-colfileiras-home.XXXXXXXX")"
trap 'rm -rf "$work"' EXIT
bin="$work/test"
mkdir "$work/dados"
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-Wl,-dead_strip)
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  libs=(-Wl,--gc-sections -lm -pthread)
fi
cc "${flags[@]}" src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/fontefalha.c src/ajlog.c src/fonteregra.c src/regexjs.c src/posterprov.c src/redeurl.c src/colecoes.c src/colfileiras.c src/homekitapp.c src/dados.c src/homekit.c src/js.c src/catordem.c src/fileiras.c src/homefil.c src/artehero.c src/cwordem.c src/cwretido.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/colfileiras_home.c tests/amigosfil_stub.c tests/home_boundary_stub.c "${cflags[@]}" "${libs[@]}" -o "$bin"
NUVIO_DADOS="$work/dados" "$bin"
