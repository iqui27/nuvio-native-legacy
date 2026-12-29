#!/bin/sh
# Exercita a cápsula de formatos sem SDL em execução nem rede.
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-selos.XXXXXX")
trap 'rm -f "$bin"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  inc="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  link="-Wl,-dead_strip"
else
  inc="$(pkg-config --cflags sdl2 glesv2) -DNV_LINUX_DESKTOP"
  link="-Wl,--gc-sections"
fi
san=""
if [ "${SANITIZE:-0}" = 1 ]; then san="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
cc -std=gnu11 -O1 -Wall -Wextra -Wno-misleading-indentation -Wno-deprecated-declarations \
  -ffunction-sections -fdata-sections -Isrc $inc $san tests/player_osd_selos.c src/audioinfo.c src/badges.c \
  $link -lm -o "$bin"
"$bin"
