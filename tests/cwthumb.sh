#!/bin/bash
# O card de "Continuar assistindo" mostra o still do episodio quando
# "Miniatura do episodio" esta ligada (relato da Shield, teste 318.3).
# Ver tests/cwthumb_home.c.
set -eu
cd "$(dirname "$0")/.."
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwthumb.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/ajlog.c src/posterprov.c \
  src/redeurl.c src/colecoes.c src/js.c src/metaprov.c src/catordem.c src/fileiras.c tests/dados_ler_estado_stub.c src/homefil.c \
  src/artehero.c src/cwordem.c src/cwretido.c src/fonteregra.c src/regexjs.c \
  src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/cwthumb_home.c tests/amigosfil_stub.c tests/home_boundary_stub.c \
  -Isrc -DNV_SHOT_HOOKS -o "$work/test" -O1 -g -ffunction-sections -fdata-sections \
  "${nvport[@]}" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -Wno-deprecated-declarations -Wno-macro-redefined
"$work/test"
