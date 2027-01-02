#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lunaapp.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -DNV_LUNAAPP_TEST -Wall -Wextra -Werror)
libs=(-pthread)
if [ "$(uname -s)" != Darwin ]; then libs+=(-ldl); fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  libs+=(-fsanitize=address,undefined)
fi
"${CC:-cc}" "${flags[@]}" tests/lunaapp_vida.c -o "$dir/test" "${libs[@]}"
"$dir/test"
