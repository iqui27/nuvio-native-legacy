#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# The account sync never pulls a Next Up card back.
#
#   SANITIZE=1 bash tests/cw_sync_next_up.sh
set -euo pipefail
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
binary="$(mktemp "$TMPDIR/nuvio-cw-sync-next-up.XXXXXX")"
trap 'rm -f "$binary"' EXIT
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/proximo.c tests/cw_sync_next_up.c \
  -Isrc -o "$binary" -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$binary" | { grep -vE "^\[(perf|cat)\]" || true; }
