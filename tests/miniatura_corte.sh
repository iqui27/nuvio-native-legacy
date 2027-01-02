#!/bin/bash
# Seek thumbnails: black bars cut and the tile filled (tests/miniatura_corte.c). Needs the FFmpeg dev headers;
# with the ffmpeg command line it also runs the whole engine on two letterboxed clips it makes.
set -eu
cd "$(dirname "$0")/.."
tmp="${TMPDIR:-/tmp}"
out="$tmp/nuvio-miniatura-corte"
cc -std=gnu11 -O1 -g -Wall -Wno-unused-function tests/miniatura_corte.c -Isrc -o "$out" \
  $(pkg-config --cflags --libs libavformat libavcodec libavutil) -lm -lpthread
clips=()
if command -v ffmpeg >/dev/null; then
  # 1920x800 picture (2.40:1) painted into 1920x1080, 12 s, a keyframe every 2 s
  vf="testsrc2=size=1920x800:rate=24,pad=1920:1080:0:140:black"
  ffmpeg -loglevel error -y -f lavfi -i "$vf" -t 12 -c:v libx264 -g 48 -pix_fmt yuv420p "$tmp/nv-corte-264.mkv" && clips+=("$tmp/nv-corte-264.mkv")
  ffmpeg -loglevel error -y -f lavfi -i "$vf" -t 12 -c:v libx265 -x265-params "keyint=48:log-level=error" -pix_fmt yuv420p10le \
    -color_trc smpte2084 -color_primaries bt2020 -colorspace bt2020nc "$tmp/nv-corte-265.mkv" && clips+=("$tmp/nv-corte-265.mkv")
fi
"$out" "${clips[@]}"
