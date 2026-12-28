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
tmp="$(mktemp -d "$TMPDIR/nuvio-cw-sync-next-up.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc ${flags[@]+"${flags[@]}"} -Dmalloc=nvTestMalloc src/catalogo.c \
  -Isrc -c -o "$tmp/catalogo.o" -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
cc ${flags[@]+"${flags[@]}"} src/proximo.c tests/cw_sync_next_up.c "$tmp/catalogo.o" \
  -Isrc -o "$tmp/test" -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
if "$tmp/test" >"$tmp/output" 2>&1; then
  rc=0
else
  rc=$?
fi
grep -vE "^\[(perf|cat)\]" "$tmp/output" || true
exit "$rc"
