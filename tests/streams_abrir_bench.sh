#!/bin/bash
# #705: scaling bench da abertura da folha de fontes (custo algoritmico).
set -euo pipefail
cd "$(dirname "$0")/.."
CACHE_DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-bench705.XXXXXX")
trap 'rm -rf "$CACHE_DIR"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [[ "$source" != src/main.c && "$source" != src/streams.c ]] && sources+=("$source")
done
cc -c tests/streams_abrir_bench.c -Isrc -o "$CACHE_DIR/bench.o" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined
cc "${sources[@]}" "$CACHE_DIR/bench.o" -Isrc -o "$CACHE_DIR/test" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
if [ "${1:-}" = "--print-binary" ]; then cp "$CACHE_DIR/test" "${TMPDIR:-/tmp}/nuvio-bench705-bin" && echo "${TMPDIR:-/tmp}/nuvio-bench705-bin"; else "$CACHE_DIR/test" "$@"; fi
