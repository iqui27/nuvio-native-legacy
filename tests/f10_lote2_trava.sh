#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/f10-trava.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -Isrc -O1 -g -Wall -Wextra)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
if [[ -d /opt/homebrew/include/SDL2 ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
elif pkg-config --exists sdl2; then
  read -r -a sdl_flags <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdl_flags[@]}")
fi
"${CC:-cc}" "${flags[@]}" src/travaui.c src/trava.c src/dados.c src/js.c tests/f10_lote2_trava.c -lm -o "$work/trava"
NUVIO_DADOS="$work" "$work/trava"
