#!/bin/bash
# Offline production geometry/picker regression; no SDL or network initialization.
set -euo pipefail
cd "$(dirname "$0")/.."
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-i616.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
  -ffunction-sections -fdata-sections -Wno-deprecated-declarations -Wno-macro-redefined)
cc "${flags[@]}" src/catalogo.c src/progresso.c src/focus.c src/ajustes.c \
  src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c \
  src/fileiras.c tests/dados_ler_estado_stub.c src/artehero.c src/corviva.c src/cwordem.c src/cwretido.c \
  src/curadoria.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/i616.c tests/amigosfil_stub.c tests/home_boundary_stub.c \
  -DCURADORIA_TESTE "${nvport[@]}" -o "$work/home"
cc "${flags[@]}" -DI616_PICKER tests/i616.c "${nvport[@]}" -o "$work/picker"
rc=0
"$work/home" || rc=1
"$work/picker" || rc=1
exit "$rc"
