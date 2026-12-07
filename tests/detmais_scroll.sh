#!/bin/bash
# 13-row More popover at 130% text: cap the panel and keep focus visible.
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
out=$(mktemp -d "${TMPDIR%/}/nuvio-detmais-scroll.XXXXXX")
trap 'rm -rf "$out"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ] && [ "$source" != src/detmais.c ]; then sources+=("$source"); fi
done
cc "${sources[@]}" tests/detmais_scroll_test.c -Isrc -o "$out/detmais-scroll" \
  -O1 -g -DAJUSTES_TESTE -DNV_SHOT_HOOKS -DNV_TRAKT_CLIENT_ID='"x"' -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$out/detmais-scroll"
