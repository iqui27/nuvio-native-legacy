#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
B=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plrui-alfa.XXXXXX"); trap 'rm -rf "$B"' EXIT
san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
if [ "$(uname -s)" = Darwin ]; then
  cc -O1 -g "${san[@]}" tests/plrui_osd_alfa.c src/plrui.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -Wno-deprecated-declarations -Wno-macro-redefined -Wl,-undefined,dynamic_lookup -o "$B/t"
else
  # Linux: os simbolos que o teste nao define (gfx_*, layout_*) nunca sao chamados no caminho exercido.
  cc -O1 -g "${san[@]}" tests/plrui_osd_alfa.c src/plrui.c -Isrc $(pkg-config --cflags sdl2) \
    -Wno-deprecated-declarations -Wno-macro-redefined -Wl,--unresolved-symbols=ignore-all -o "$B/t" -lm
fi
"$B/t"
