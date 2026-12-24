#!/bin/bash
# Regra das Conquistas: niveis, arquivo por perfil, fila de avisos. Ver tests/conquistas.c.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-conquistas.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -Wall -Wextra -O1 -g tests/conquistas.c src/conquistasregra.c -Isrc -o "$dir/test"
"$dir/test"
