#!/bin/bash
# Aritmetica de duracao do StreamFit (ver tests/streamfitdur.c).
#   SANITIZE=1 bash tests/streamfitdur.sh  (ASan/UBSan — cobre a regressao do cast)
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -Wall -Wextra -Isrc)
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
esac
cc "${flags[@]}" tests/streamfitdur.c src/streamfitdur.c -lm -o "${TMPDIR:-/tmp}/nuvio-streamfitdur"
"${TMPDIR:-/tmp}/nuvio-streamfitdur"
