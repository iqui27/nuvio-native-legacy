#!/bin/bash
# Faixas de episodio em blocos do heap, contra um modelo. Ver tests/eps_blocos.c.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-eps-blocos.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
flags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
[ "${SANITIZE:-1}" = 0 ] && flags=()
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/js.c tests/eps_blocos.c tests/catalogo_boundary_stub.c \
  -Isrc -o "$tmp/t" -O1 -g -Wall -Wno-deprecated-declarations -pthread
"$tmp/t"
