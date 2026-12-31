#!/bin/bash
# The watched titles of the Simkl library (simkltit.c). No
# network. SANITIZE=1 or SANITIZE=thread for the sanitizers.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread); fi
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simkltit.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc ${flags[@]+"${flags[@]}"} src/simkltit.c src/js.c tests/simkltit.c \
  -Isrc -o "$dir/t" -O1 -g -Wall -Wextra -lpthread
"$dir/t"
