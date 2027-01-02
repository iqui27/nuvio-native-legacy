#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Hero copy order and measured layout, without GL/network.
set -eu
cd "$(dirname "$0")/.."
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
cc -DNV_SHOT_HOOKS src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c src/fileiras.c tests/dados_ler_estado_stub.c src/artehero.c src/cwordem.c src/buscanorm.c src/homem6.c tests/home_tex_duble.c tests/home_hero_layout.c tests/amigosfil_stub.c tests/home_boundary_stub.c \
  -Isrc -o ${TMPDIR:-/tmp}/nuvio-home-hero-layout -O1 -g -ffunction-sections -fdata-sections \
  "${nvport[@]}" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-home-hero-layout
