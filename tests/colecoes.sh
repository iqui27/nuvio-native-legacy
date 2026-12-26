#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-U,_perfis_ativo); fi
cc -O1 -g -Wall -Wextra -Isrc -Wno-misleading-indentation ${flags[@]+"${flags[@]}"} src/colecoes.c src/redeurl.c src/js.c tests/colecoes.c -o ${TMPDIR:-/tmp}/nuvio-colecoes-tests
${TMPDIR:-/tmp}/nuvio-colecoes-tests
