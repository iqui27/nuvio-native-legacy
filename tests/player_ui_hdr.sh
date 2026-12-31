#!/bin/bash
# UI em HDR: o 0,80 sai ao parar, trocar, falhar e soltar o plano. Ver tests/player_ui_hdr.c.
#   bash tests/player_ui_hdr.sh
#   ANTES_PLAYER=<player.c antigo> bash tests/player_ui_hdr.sh   # o antes (FAIL)
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ui-hdr-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
for s in src/*.c src/dts/*.c tests/player_ui_hdr.c; do
  [ "$s" = src/main.c ] && continue
  o="$tmp/$(basename "$s" .c).o"
  [ "$s" = src/player.c ] && s="${ANTES_PLAYER:-$s}"
  printf '%s\0%s\0' "$s" "$o"
done | xargs -0 -n2 -P"${JOBS:-2}" sh -c 'cc -c "$0" -o "$1" -DNV_SHOT_HOOKS -Isrc -Itests -O0 -w \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2'
cc "$tmp"/*.o -o "$tmp/t" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
"$tmp/t"
