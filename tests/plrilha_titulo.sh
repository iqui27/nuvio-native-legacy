#!/bin/bash
# Constantes do titulo delicado da Central (sem GL). bash tests/plrilha_titulo.sh
set -eu
cd "$(dirname "$0")/.."
w=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-plrt.XXXXXX"); trap 'rm -rf "$w"' EXIT
san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
cc -O1 -g "${san[@]}" tests/plrilha_titulo.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -o "$w/t" -lm -Wno-macro-redefined
"$w/t"
