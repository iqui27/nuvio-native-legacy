#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-vod-preparo.XXXXXX")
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
cc "${flags[@]}" tests/vod_preparo.c src/fontesonda.c "${linker[@]}" -lm -o "$dir/test"
"$dir/test"
