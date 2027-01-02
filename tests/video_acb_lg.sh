#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname)" = Darwin ]; then
  sdl_flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2)
  gc=-Wl,-dead_strip
else
  read -r -a sdl_flags <<< "$(pkg-config --cflags --libs sdl2)"
  gc=-Wl,--gc-sections
fi
cc -std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections -Isrc \
  tests/video_acb_lg.c src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c src/farolerro.c src/fontesonda.c "$gc" -o "$tmp/test" "${sdl_flags[@]}" -ldl -pthread -lm
"$tmp/test"
