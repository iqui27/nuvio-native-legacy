#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-video-apple-contract.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
compiler=${CC:-clang}
flags=(-std=gnu11 -Wall -Wextra -Werror -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
"$compiler" "${flags[@]}" tests/video_apple_contract.c -lm -o "$tmp/test"
"$tmp/test"
