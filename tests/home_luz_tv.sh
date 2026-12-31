#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Luz da arte por layout e altura do bloco do destaque, sem GL nem rede.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "$TMPDIR/nuvio-home-luz-tv.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
# Linux (nuvio-build): SDL pelo pkg-config e --gc-sections; o -dead_strip e do Darwin.
nvport=(-Wl,-dead_strip)
if [ "$(uname -s)" != Darwin ]; then
  nvport=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2 2>/dev/null; then read -r -a nvsdl <<< "$(pkg-config --cflags sdl2)"; nvport+=("${nvsdl[@]}"); fi
fi
verificar() {
  "${CC:-cc}" -Isrc -O2 -ffunction-sections -fdata-sections "$@" tests/home_luz_tv.c \
    "${nvport[@]}" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -Wno-deprecated-declarations -o "$work/verificar"
  "$work/verificar"
}
verificar
verificar -DNV_TOUCH_UI
verificar -DNV_TOUCH_UI -DNV_DESKTOP_UI
