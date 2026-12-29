#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-decisao-parcial.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  sdk=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  linker=(-Wl,--gc-sections)
fi
flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -Wno-unused-function
       -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP "${sdk[@]}")
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
# Cada variante usa seu próprio diretório de preferências.
for modo in padrao 0 1; do
  extra=()
  if [ "$modo" != padrao ]; then extra+=("-DNV_PLAY_PARCIAL_RECUPERACAO=$modo"); fi
  mkdir "$dir/$modo"
  "${CC:-cc}" "${flags[@]}" ${extra[@]+"${extra[@]}"} tests/fonte_decisao_parcial.c \
    src/fonteauto.c src/fontefalha.c src/fontefiltro.c src/linguas.c src/fonteantecipa.c \
    "${linker[@]}" -lm -o "$dir/test"
  "$dir/test" "$dir/$modo"
done
