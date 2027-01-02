#!/bin/bash
# Simkl episode -> row of the page's list (simkleps.c). No network, no SDL.
# tests/simkleps_casos.tsv holds public catalogue data (numbers, dates, titles).
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simkleps.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc ${flags[@]+"${flags[@]}"} tests/simkleps.c -Isrc -o "$dir/t" -O1 -g -Wall -Wextra -Wno-missing-field-initializers
"$dir/t" tests/simkleps_casos.tsv
