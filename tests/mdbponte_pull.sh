#!/bin/bash
# Retentativa do pull de vistos do MDBList (pagina do meio que falha).
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -std=gnu11 -Isrc -pthread -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
dir="$(mktemp -d)"
trap 'rm -rf "$dir"' EXIT
cc "${flags[@]}" tests/mdbponte_pull.c src/aiojson.c src/js.c -lm -o "$dir/t"
"$dir/t"
