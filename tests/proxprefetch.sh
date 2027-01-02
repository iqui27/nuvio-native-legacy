#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-proxprefetch.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
  linker=(-Wl,--gc-sections -lm)
fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/proxprefetch.c src/posplay.c src/proximo.c src/intro.c src/velocidade.c src/addons.c src/addonevent.c src/farolanel.c src/addonmodo.c src/watchstate.c src/idcanal.c src/fontefalha.c src/addonstats.c src/js.c src/capmkv.c "${linker[@]}" -o "$dir/teste"
"$dir/teste"
