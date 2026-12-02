#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-marca.XXXXXX"); trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -O1 -g -Isrc -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/marca.c src/idioma.c -o "$work/marca"
"$work/marca"
