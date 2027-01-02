#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontescanais-token.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-Wall -Wextra -Werror -std=gnu11 -g -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" tests/fontescanais_token.c -o "$work/t"
"$work/t"
