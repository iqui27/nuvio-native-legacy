#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# TASK-238: confinamento do diretorio de dados (path traversal).
#   bash tests/dados_traversal.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/dados_traversal.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dados-trav.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc -O1 -g -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Isrc -I/opt/homebrew/include \
  tests/dados_traversal.c src/dados.c src/androidcache.c -lz -lm -lpthread \
  "${flags[@]}" -o "$DIR/teste" 2>"$DIR/cc.log" || { cat "$DIR/cc.log"; exit 1; }
TMPDIR="$DIR" ASAN_OPTIONS=detect_leaks=0 "$DIR/teste"
