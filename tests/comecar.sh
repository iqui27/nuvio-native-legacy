#!/bin/bash
# Regra do Começar: quando aparece e o que fica gravado. Ver tests/comecar.c.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-comecar.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -Wall -Wextra -O1 -g tests/comecar.c src/comecarregra.c -Isrc -o "$dir/test"
"$dir/test"
echo "comecar: tudo ok"
