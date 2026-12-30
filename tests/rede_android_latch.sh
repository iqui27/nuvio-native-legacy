#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-android-latch.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
libs=(-pthread)
if [ "$(uname -s)" = Darwin ]; then libs+=(-Wl,-dead_strip); fi
cc -O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Isrc \
  tests/rede_android_latch.c src/redeurl.c "${libs[@]}" -o "$tmp/test"
"$tmp/test"
