#!/bin/bash
# Simkl's watched episodes on the show page (simklvisto.c). No network, no SDL.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread); fi
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simklvisto.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc ${flags[@]+"${flags[@]}"} src/simkleps.c src/simkllista.c src/vistoep.c src/js.c tests/simklvisto.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -o "$dir/t" -O1 -g -Wall -Wextra \
  -Wno-unused-parameter -Wno-missing-field-initializers -lpthread
"$dir/t"
