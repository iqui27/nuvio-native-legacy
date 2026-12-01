#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aiojson.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
cc "${flags[@]}" tests/aiojson.c src/aiojson.c -o "$work/aiojson"
"$work/aiojson"
