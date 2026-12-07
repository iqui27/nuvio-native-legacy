#!/bin/sh
set -eu
out="${TMPDIR:-/tmp}/nuvio-video-apple-contract"
cc -std=gnu11 -Wall -Wextra -Werror tests/video_apple_contract.c -o "$out"
"$out"
rm -f "$out"
