#!/bin/bash
# O cartaz que vira age no titulo que mostra; sem janela nem rede.
set -euo pipefail
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/vertudo.c) continue;; esac
  sources+=("$source")
done
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-colecao-virada.XXXXXXXX")
log=$(mktemp "${TMPDIR:-/tmp}/nuvio-colecao-virada-log.XXXXXXXX")
trap 'rm -f "$bin" "$log"' EXIT
if ! "${CC:-cc}" "${sources[@]}" tests/colecao_virada.c -Isrc -o "$bin" -O1 \
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined >"$log" 2>&1; then
  cat "$log" >&2
  exit 1
fi
"$bin"
