#!/usr/bin/env bash
# O que o Sense conta da reproducao pausada (src/sensepausa.c) e o que ele
# escreve disso (psTextos de src/sensepausaui.h), sem player nem rede.
#
#   bash tests/sensepausa.sh
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sensepausa.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
sdl=()
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
elif [ -d /opt/homebrew/include/SDL2 ]; then
  sdl=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fi
sed -n '/^static const char \*psResolucao/,/^static void psVeredito/p' src/sensepausaui.h | sed '$d' > "$tmp/pstextos.inc"
"${CC:-cc}" -std=gnu11 -O1 -g -Wall -Wextra -Wno-deprecated-declarations -Isrc -I"$tmp" "${sdl[@]}" \
  tests/sensepausa.c src/sensepausa.c src/idioma.c -lm -o "$tmp/teste"
"$tmp/teste"
