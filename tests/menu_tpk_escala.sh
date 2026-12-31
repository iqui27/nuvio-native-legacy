#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
out="$TMPDIR/nuvio-menu-tpk-escala"
if [ "$(uname -s)" = Darwin ]; then
  cc tests/menu_tpk_escala.c -DNV_TPK -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -Wno-deprecated-declarations -Wno-macro-redefined \
    -Wl,-undefined,dynamic_lookup -o "$out"
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 2>/dev/null || echo '')"
  cc tests/menu_tpk_escala.c -DNV_TPK -Isrc "${cflags[@]}" \
    -Wno-deprecated-declarations -Wno-macro-redefined \
    -Wl,--unresolved-symbols=ignore-all -o "$out" -lm
fi
"$out"
echo "menu_tpk_escala.sh: PASS"
