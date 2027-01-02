#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
WORK=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-desktop-ui.XXXXXXXX")
trap 'rm -rf "$WORK"' EXIT
# src/homem6.c entra porque desktop_home.c inclui home.c, e empurraHero()
# chama m6_ativo(). No Linux o link e estrito: SDL via pkg-config,
# --gc-sections e dubles fracos que abortam se forem chamados.
flags=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -Wl,-dead_strip -Wl,-undefined,dynamic_lookup -L/opt/homebrew/lib -lSDL2)
else
  read -r -a sdlc <<< "$(pkg-config --cflags sdl2)"
  read -r -a sdll <<< "$(pkg-config --libs sdl2)"
  flags+=("${sdlc[@]}" tests/desktop_ui_stub.c -Wl,--gc-sections "${sdll[@]}" -lm)
fi
for source in tests/desktop_ui.c tests/desktop_home.c; do
  cc "$source" src/buscanorm.c src/homem6.c -DNV_TOUCH_UI -DNV_DESKTOP_UI \
    -Isrc -Wno-deprecated-declarations -ffunction-sections -fdata-sections \
    "${flags[@]}" -o "$WORK/check"
  "$WORK/check"
done
