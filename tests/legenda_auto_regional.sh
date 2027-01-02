#!/bin/bash
# #777 pelo chamador real (legendaAutomatica de faixas.c): ver tests/legenda_auto_regional.c.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legenda-auto-regional.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
cc tests/legenda_auto_regional.c src/legauto.c src/linguas.c src/legtemp.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -std=gnu11 -ffunction-sections -fdata-sections "$gc" \
  -Wall -Wextra -Wno-unused-function -Wno-macro-redefined -o "$work/t"
"$work/t" >/dev/null
echo "legenda_auto_regional.sh: ok"
