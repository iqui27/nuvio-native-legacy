#!/bin/bash
# Saved-source readiness and room failure must never trap solo playback.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-juntos-62.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  plat_i=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  plat_l=(-L/opt/homebrew/lib -lSDL2)
  strip=(-Wl,-dead_strip)
else
  read -r -a plat_i <<< "$(pkg-config --cflags sdl2)"
  read -r -a plat_l <<< "$(pkg-config --libs sdl2) -lm"
  strip=(-Wl,--gc-sections)
fi
cc -std=gnu11 -O1 -g -DNV_ANDROID -DJUNTOS_TCL -DJUNTOS_62 -Isrc \
  "${plat_i[@]}" \
  -ffunction-sections -fdata-sections tests/juntos_fluxo.c src/juntosfonte.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c tests/nvbackend_stub.c -DNV_REC_URL='"http://fixture.invalid"' \
  "${plat_l[@]}" "${strip[@]}" -o "$work/flow"
"$work/flow"
