#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-horizonte.XXXXXX"); trap 'rm -f "$bin"' EXIT
"${CC:-cc}" -std=c99 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/horizonte.c -lm -o "$bin"
"$bin"
