#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# TASK-243: distancia/corte de temporadas sem signed overflow (UBSan).
#   bash tests/epdist_overflow.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/epdist_overflow.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-epdist.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
cc -O1 -g -std=gnu11 -w -Isrc -I/opt/homebrew/include \
  tests/epdist_overflow.c -lz -lm -lpthread \
  "${flags[@]}" -o "$DIR/teste"
ASAN_OPTIONS=detect_leaks=0 "$DIR/teste"
