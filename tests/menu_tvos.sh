#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/menu-tvos.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 -Wl,-dead_strip -Wl,-undefined,dynamic_lookup)
else
  read -r -a flags <<< "$(pkg-config --cflags --libs sdl2)"
  flags+=(-Wl,--gc-sections -lm)
fi
for mode in desktop touch; do
  if [ "$mode" = touch ]; then flags+=(-DNV_TOUCH_UI); fi
  cc tests/menu_tvos.c -Isrc -ffunction-sections -fdata-sections \
    "${flags[@]}" -o "$work/check"
  "$work/check"
done
