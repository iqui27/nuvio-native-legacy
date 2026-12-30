#!/bin/bash
# Real SDL/libmpv smoke; no full application build or account settings.
set -euo pipefail
cd "$(dirname "$0")/.."
repeticoes=${2-1}
if [[ ${1:-} != --local || $# -gt 2 || ! $repeticoes =~ ^[1-9][0-9]{0,3}$ ]]; then
  printf 'Uso: bash tests/mpv_visual.sh --local [1..9999]\n' >&2
  exit 2
fi
WORK=$(mktemp -d "${TMPDIR:-/tmp}/mpv-color.XXXXXXXX")
trap 'rm -rf "$WORK"' EXIT
if [[ $(uname -s) = Linux ]]; then
  read -r -a mpv_flags <<< "$(pkg-config --cflags --libs sdl2 gl mpv) -lm -ldl -pthread"
else
  prefix="${NUVIO_DESKTOP_PREFIX:-/opt/homebrew}"
  mpv_flags=(-I"$prefix/include" -I"$prefix/include/SDL2" -L"$prefix/lib" -lSDL2 -framework OpenGL -lmpv)
fi
printf '1\n00:00:00,000 --> 00:00:05,800\nDesktop subtitle smoke\n' > "$WORK/sub.srt"
ffmpeg -nostdin -v error -f lavfi -i 'color=red:s=320x180:r=24:d=6,drawbox=x=0:y=90:w=320:h=90:color=blue:t=fill,drawbox=x=60:y=8:w=64:h=64:color=white:t=fill:enable=gte(t\,4.5)'  \
  -f lavfi -i 'sine=frequency=440:duration=6' -f lavfi -i 'sine=frequency=880:duration=6' \
  -i "$WORK/sub.srt" -map 0:v -map 1:a -map 2:a -map 3:s \
  -c:v mpeg4 -q:v 2 -c:a pcm_s16le -c:s srt -metadata:s:a:0 language=eng \
  -metadata:s:a:1 language=por "$WORK/fixture.mkv"
cc -std=gnu11 -O1 -DNV_DESKTOP_MPV -DNV_MPV_TEST -DNV_MPV_VISUAL -Wno-deprecated-declarations \
  -I src \
  tests/video_desktop_mpv.c tests/mpv_oracle.c src/video.c src/video_modo.c \
  "${mpv_flags[@]}" -o "$WORK/smoke"
failures=0
for ((i=0;i<repeticoes;++i)); do
  echo "TRIAL=$((i+1))"
  "$WORK/smoke" "$WORK/fixture.mkv" "$WORK/sub.srt" || failures=1
done
exit "$failures"
