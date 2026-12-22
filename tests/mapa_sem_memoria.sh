#!/bin/bash
# Falta de memoria no cruzamento do mapa do gosto. Ver tests/mapa_sem_memoria.c.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mapa-mem.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
gc=(-Wl,--gc-sections); [ "$(uname -s)" = Darwin ] && gc=(-Wl,-dead_strip)
cc -O1 -g -Wall -Wno-unused-function -Wno-deprecated-declarations -Wno-format-truncation \
  -ffunction-sections -fdata-sections -Isrc \
  tests/mapa_sem_memoria.c src/js.c src/farolgosto.c -lm -pthread "${gc[@]}" -o "$tmp/t"
"$tmp/t"
