#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

work=$(mktemp -d)
srv=""
cleanup() {
  if [ -n "$srv" ]; then kill "$srv" 2>/dev/null || true; wait "$srv" 2>/dev/null || true; fi
  rm -rf "$work"
}
trap cleanup EXIT

ffmpeg -v error -f lavfi -i testsrc2=s=64x64:r=25:d=3 \
  -f lavfi -i sine=frequency=440:sample_rate=48000:d=3 \
  -map 0:v -map 1:a -c:v libx264 -preset ultrafast -g 25 \
  -ac 6 -c:a truehd -strict experimental "$work/thd51.mkv"

ffmpeg -v error -f lavfi -i testsrc2=s=64x64:r=25:d=3 \
  -f lavfi -i sine=frequency=520:sample_rate=48000:d=3 \
  -map 0:v -map 1:a -c:v libx264 -preset ultrafast -g 25 \
  -ac 6 -c:a ac3 "$work/ac3_51.mkv"

FF_CFLAGS=$(pkg-config --cflags libavformat libavcodec libswresample libavutil)
FF_LIBS=$(pkg-config --libs libavformat libavcodec libswresample libavutil)

"${CC:-cc}" -std=gnu11 -O1 -g -Wall -Wextra ${EXTRA_CFLAGS:-} $FF_CFLAGS -Isrc \
  tests/dts_p3a_motor.c src/rede.c src/redeurl.c \
  $FF_LIBS -lz -lm -lpthread -ldl -o "$work/dts_p3a_motor"

python3 tests/dts_tpk_servidor_origem.py "$work" "$work/port" "$work/origin.log" &
srv=$!
for _ in $(seq 50); do [ -s "$work/port" ] && break; sleep 0.1; done
port=$(cat "$work/port")

"$work/dts_p3a_motor" \
  "http://127.0.0.1:$port/thd51.mkv" \
  "http://127.0.0.1:$port/ac3_51.mkv"
