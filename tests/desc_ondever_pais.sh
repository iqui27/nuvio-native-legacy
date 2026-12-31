#!/bin/bash
# So o que fotosDoElenco alcanca: o resto de descoberta.c e ondever.c e
# descartado na ligacao, sem dublar o app inteiro.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-desc-pais.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-Isrc -std=gnu11 -pthread -ffunction-sections -fdata-sections -w ${NV_CFLAGS:-} -UNDEBUG)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wl,-dead_strip)
else
  flags+=(-DNV_LINUX_DESKTOP -Wl,--gc-sections)
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
fi
cc tests/desc_ondever_pais.c src/ondever.c src/artefontes.c src/js.c "${flags[@]}" -o "$work/test"
"$work/test"
