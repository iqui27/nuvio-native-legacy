#!/bin/bash
# TASK-257: musica — interpretador de JSON hostil, playlist e paginacao sob ASan/UBSan.
#   bash tests/musica_hostil.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/musica_hostil.sh
set -eu
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
DIR=$(mktemp -d "${TMPDIR%/}/nuvio-musica-hostil.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
flags=(-O1 -g -std=gnu11 -Wall -Wextra -DNV_REC_URL='""' -Isrc)
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
cc "${flags[@]}" tests/musica_hostil.c src/musica.c src/js.c -o "$DIR/teste" -lpthread
leak=0; [ "$(uname -s)" = Linux ] && leak=1
ASAN_OPTIONS=detect_leaks=$leak "$DIR/teste"
