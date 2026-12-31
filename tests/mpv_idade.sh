#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ "${1:-}" = --local ]]
prefix="${NUVIO_DESKTOP_PREFIX:-/opt/homebrew}"
WORK=$(mktemp -d "${TMPDIR:-/tmp}/mpv-delay.XXXXXXXX")
trap 'rm -rf "$WORK"' EXIT
if [[ $(uname -s) = Linux ]]; then
  read -r -a mpv_flags <<< "$(pkg-config --cflags --libs sdl2 gl mpv) -lm -ldl -pthread"
else
  mpv_flags=(-I"$prefix/include" -I"$prefix/include/SDL2" -L"$prefix/lib" -lSDL2 -framework OpenGL -lmpv)
fi
printf '1\n00:00:00,000 --> 00:00:05,800\nDesktop subtitle smoke\n' > "$WORK/sub.srt"
ffmpeg -nostdin -v error -filter_threads 1 -f lavfi \
  -i "color=red:s=320x180:r=24:d=6,drawbox=x=0:y=90:w=320:h=90:color=blue:t=fill,drawbox=x=60:y=15:w=64:h=48:color=white:t=fill:enable='gte(t,4.5)'" \
  -f lavfi -i 'anullsrc=r=48000:cl=mono:d=6' -f lavfi -i 'anullsrc=r=48000:cl=mono:d=6' \
  -i "$WORK/sub.srt" -map 0:v -map 1:a -map 2:a -map 3:s \
  -c:v mpeg4 -threads 1 -q:v 2 -c:a pcm_s16le -c:s srt -metadata:s:a:0 language=eng \
  -metadata:s:a:1 language=por "$WORK/fixture.mkv"
ffmpeg -nostdin -v error -f lavfi -i 'color=lime:s=320x180:r=24:d=5' \
  -c:v mpeg4 -threads 1 -q:v 2 "$WORK/second.mkv"
cc -std=gnu11 -O1 -DNV_DESKTOP_MPV -DNV_MPV_TEST -Wno-deprecated-declarations \
  -I src tests/mpv_idade.c tests/mpv_tick_clock.c src/video_modo.c \
  "${mpv_flags[@]}" -o "$WORK/smoke"
"$WORK/smoke" "$WORK/fixture.mkv" "$WORK/sub.srt" "$WORK/second.mkv"
