#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tmdb-denovo.XXXXXX"); trap 'rm -rf "$D"' EXIT
${CC:-cc} -O1 -g -Wall -Wno-misleading-indentation -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/tmdb_denovo.c src/equipe.c src/parceria.c src/cbartes.c src/js.c -o "$D/t" \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lm -pthread
"$D/t"
