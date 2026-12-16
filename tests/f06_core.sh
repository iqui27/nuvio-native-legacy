#!/bin/bash
set -euo pipefail
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
SANITIZE="${SANITIZE:-0}"
FLAGS=(-std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -Isrc)
if [ "$SANITIZE" = "1" ]; then
  FLAGS+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
DIR=$(mktemp -d "${TMPDIR}/nuvio-f06-core.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
"$CC" "${FLAGS[@]}" tests/f06_core.c -o "$DIR/f06_core"
"$DIR/f06_core"
