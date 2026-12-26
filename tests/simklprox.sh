#!/bin/bash
# The next episode of an anime on the Continue watching card (simklprox.c). No
# network. SANITIZE=1 or SANITIZE=thread for the sanitizers.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread); fi
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simklprox.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc ${flags[@]+"${flags[@]}"} src/simkleps.c src/simkllista.c src/js.c tests/simklprox.c \
  -Isrc -o "$dir/t" -O1 -g -Wall -Wextra -lpthread
"$dir/t" tests/simklprox_casos.tsv
