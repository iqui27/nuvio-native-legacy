#!/bin/bash
# Sagas da aba Coleções (src/sagas.c): leitura da resposta, cache e fila.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sagas.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
${CC:-cc} -std=gnu11 -Wall -Isrc $(pkg-config --cflags sdl2) tests/sagas.c src/js.c \
  $(pkg-config --libs sdl2) -lm -pthread -o "$tmp/t"
"$tmp/t"
