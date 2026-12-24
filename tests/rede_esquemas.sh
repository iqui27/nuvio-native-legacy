#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# TASK-235: esquemas perigosos (file/gopher/dict/ftp) nao sao buscados.
#   bash tests/rede_esquemas.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/rede_esquemas.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-rede-esquemas.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc -O1 -g -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Isrc -I/opt/homebrew/include \
  tests/rede_esquemas.c src/rede.c src/redeurl.c -lz -lm -lpthread \
  "${flags[@]}" -o "$DIR/teste"
TMPDIR="$DIR" ASAN_OPTIONS=detect_leaks=0 "$DIR/teste"
