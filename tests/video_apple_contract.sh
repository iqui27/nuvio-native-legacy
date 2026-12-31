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
if [[ $(uname -s) == Darwin ]]; then
  "$compiler" "${flags[@]}" -fobjc-arc -Wno-deprecated-declarations -DNV_APPLE_AVPLAYER=1 \
    tests/video_apple_start.m -framework Foundation -framework AppKit -framework QuartzCore \
    -framework CoreMedia -framework AVFoundation -o "$tmp/start"
  "$tmp/start"
  # Opt in on a Mac with ffmpeg and permission to use VideoToolbox.
  if [[ ${APPLE_SMOKE:-0} == 1 ]]; then
    ffmpeg -loglevel error -f lavfi -i color=c=black:size=320x240:rate=24:duration=7 \
      -vcodec libx264 -threads 1 -profile:v baseline -g 24 -pix_fmt yuv420p \
      -movflags faststart "$tmp/local.mp4"
    "$tmp/start" "$tmp/local.mp4"
  fi
fi
