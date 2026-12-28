#!/bin/bash
# As pecas do inspetor dos Ajustes contra as do prototipo (precisa do node).
#   bash tests/ajustes_pecas.sh
set -eu
cd "$(dirname "$0")/.."
command -v node >/dev/null || { echo "SKIP: node nao encontrado"; exit 0; }
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pecas.XXXXXX")
trap 'rm -rf "$dir"' EXIT
node --no-warnings --expose-internals tools/ajustes-pecas/gerar.mjs --check
node tests/ajustes_pecas.mjs "$dir/amostras.h"
${CC:-cc} -std=gnu11 -O1 -Wall -Werror -Wno-unused-function -DAMOSTRAS="\"$dir/amostras.h\"" tests/ajustes_pecas.c -o "$dir/teste" -lm
"$dir/teste"
