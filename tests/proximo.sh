#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
flags=(-O1 -g -ffunction-sections -fdata-sections "$gc" -Isrc \
       -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
       -Wno-macro-redefined -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# tests/proximo.c inclui src/proximo.c direto: a regra nao depende de nada do
# app (nem SDL, nem catalogo.c), entao nao ha o que linkar alem dela.
cc ${flags[@]+"${flags[@]}"} tests/proximo.c -o ${TMPDIR:-/tmp}/nuvio-proximo-tests
${TMPDIR:-/tmp}/nuvio-proximo-tests
