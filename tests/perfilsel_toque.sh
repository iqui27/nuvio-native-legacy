#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-perfilsel-toque.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
       -ffunction-sections -fdata-sections -pthread -Wno-deprecated-declarations)
libs=()
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup);
else flags+=(-Wl,--gc-sections); libs+=(-lm); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/perfilsel_toque.c -o "$dir/teste" ${libs[@]+"${libs[@]}"}
"$dir/teste"
