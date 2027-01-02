#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
flags=(-O1 -g -DNV_SHOT_HOOKS -DCURADORIA_TESTE -Isrc -pthread -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-colfileiras-home.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
cc "${flags[@]}" src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/ajlog.c src/fonteregra.c src/regexjs.c src/posterprov.c src/redeurl.c src/colecoes.c src/colfileiras.c src/js.c src/catordem.c src/fileiras.c tests/dados_ler_estado_stub.c src/artehero.c src/cwordem.c src/cwretido.c src/homefil.c src/curadoria.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/homerefresh.c tests/amigosfil_stub.c tests/home_boundary_stub.c "${nvport[@]}" -o "$bin"
"$bin"
