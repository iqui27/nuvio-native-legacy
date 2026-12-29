#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/playinicio.c -o "$d/test"
"$d/test" > "$d/log"
grep -q 'id=1 tentativa=2 evento=quadro ms=400 carga_ms=100' "$d/log"
test "$(grep -c 'evento=estavel ' "$d/log")" -eq 1
echo "playinicio: OK"
