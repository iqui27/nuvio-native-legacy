#!/bin/bash
# Lip sync of the Samsung DTS converter (#1791), measured on the host: see
# tests/dts_tpk_sincronia.c. Needs the same things as dts_tpk_servidor.sh
# (FFmpeg built with NUVIO_DTS_TARGET=tpk in NUVIO_DTS_ROOT, and the system
# ffmpeg CLI with libx264 and the dca/truehd encoders for the fixtures).
set -eu
cd "$(dirname "$0")/.."
ROOT=${NUVIO_DTS_ROOT:-/opt/nuvio-dts}
if [ ! -f "$ROOT/lib/libavformat.a" ] || ! command -v ffmpeg >/dev/null; then
  echo "dts_tpk_sincronia: skipped (needs FFmpeg for the .tpk in $ROOT and the ffmpeg CLI)"
  exit 0
fi
work=$(mktemp -d /tmp/nuvio-dts-sincronia.XXXXXX)
pid=''
trap 'if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || true; fi; rm -rf "$work"' EXIT
mkdir "$work/src"
s=$work/src

# 30 s, 24 fps, a keyframe every 2 s; white noise, the same in every channel.
fixture() { # name rate seed codec... : video + one noise track
  local name=$1 rate=$2 seed=$3; shift 3
  ffmpeg -v error -f lavfi -i testsrc2=s=320x180:r=24 -f lavfi -i "anoisesrc=r=$rate:a=0.25:seed=$seed" -t 30 \
    -filter_complex "[1:a]pan=5.1|FL=c0|FR=c0|FC=c0|LFE=c0|BL=c0|BR=c0[a]" -map 0:v -map "[a]" \
    -c:v libx264 -preset ultrafast -g 48 -keyint_min 48 -sc_threshold 0 -pix_fmt yuv420p "$@" "$s/$name"
}
dca=(-c:a dca -strict -2 -b:a 1509k)
fixture dts.mkv 48000 1 "${dca[@]}"
fixture dts.mp4 48000 2 "${dca[@]}"
fixture dts441.mkv 44100 3 "${dca[@]}"
fixture truehd.mkv 48000 4 -c:a truehd -strict -2
fixture b.mkv 48000 5 "${dca[@]}"
# A second DTS track (the audio menu's other pick) that starts 0.5 s late.
ffmpeg -v error -i "$s/dts.mkv" -itsoffset 0.5 -i "$s/b.mkv" -map 0:v -map 0:a -map 1:a -c copy -t 30 "$s/two.mkv"
# 64 ms of nothing in the audio at 10 s, and again at 20 s (a file joined from
# parts, or with frames lost): the picture goes on, the audio's timestamps jump.
ffmpeg -v error -i "$s/dts.mkv" -c copy \
  -bsf:a "setts=pts=PTS+(gte(PTS*TB\,10)+gte(PTS*TB\,20))*0.064/TB:dts=DTS+(gte(DTS*TB\,10)+gte(DTS*TB\,20))*0.064/TB" "$s/holes.mkv"
retime() { # name expression-of-T(seconds)-in-seconds: audio timestamps += it
  ffmpeg -v error -i "$s/dts.mkv" -c copy -bsf:a "setts=pts=PTS+(${2//T/(PTS*TB)})/TB:dts=DTS+(${2//T/(DTS*TB)})/TB" "$s/$1"
}
# The opposite step: 8 ms of overlap at 10 s and at 20 s.
retime overlap.mkv '0-(gte(T\,10)+gte(T\,20))*0.008'
# The audio's timestamps run 0.2 % faster than its samples (60 ms in 30 s).
retime drift.mkv 'T*0.002'
# Noise that must NOT move the audio: after the first second, +-3 ms on every
# other packet, and one packet stamped 40 ms late.
retime jitter.mkv 'gte(T\,1)*mod(N\,2)*0.003+between(T\,12\,12.005)*0.04'

python3 tests/dts_tpk_servidor_origem.py "$s" "$work/port" "$work/origem.log" &
pid=$!
for _ in $(seq 50); do [ -s "$work/port" ] && break; sleep 0.1; done
port=$(cat "$work/port")
flags=()
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
${CC:-cc} ${flags[@]+"${flags[@]}"} -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-misleading-indentation \
  -DNV_TPK -DNV_DTS_FFMPEG -I"$ROOT/include" -Isrc \
  tests/dts_tpk_sincronia.c src/dts/dts_remux.c src/dts/dts_engine.c src/rede.c src/redeurl.c \
  "$ROOT/lib/libavformat.a" "$ROOT/lib/libavcodec.a" "$ROOT/lib/libswresample.a" "$ROOT/lib/libavutil.a" \
  -lz -lm -lpthread -ldl -o "$work/test"

fail=0
# name file mode arg [audio ordinal]: every window within TOL ms of the original.
sync() {
  local name=$1 file=$2 mode=$3 arg=$4 ord=${5:-0}
  if ! "$work/test" "http://127.0.0.1:$port/$file" "$s/${REF:-$file}" "$mode" "$arg" "$ord" > "$work/$name.log" 2>&1; then
    echo "FAIL $name: did not run"; tail -5 "$work/$name.log"; fail=1; return
  fi
  local line; line=$(grep '^max ' "$work/$name.log")
  if echo "$line" | awk '{m = $2 < 0 ? -$2 : $2; v = $8 < 0 ? -$8 : $8; exit !($6 >= 8 && m <= t && v <= 2.0)}' t="${TOL:-2}"; then
    echo "ok   $name: $line"
  else
    echo "FAIL $name: $line"; fail=1
  fi
  if [ -n "${SYNC_VERBOSE:-}" ]; then grep '^at ' "$work/$name.log"; fi
}
sync mkv-hls       dts.mkv    hls 0
sync mkv-segment5  dts.mkv    hls 5
sync mkv-seek      dts.mkv    jump 7
sync mkv-prog      dts.mkv    prog 0
sync mkv-prog-seek dts.mkv    prog 13.3
sync mp4-hls       dts.mp4    hls 0
sync mp4-seek      dts.mp4    jump 7
sync r441-hls      dts441.mkv hls 0
sync r441-seek     dts441.mkv jump 7
sync truehd-hls    truehd.mkv hls 0
sync truehd-seek   truehd.mkv jump 7
sync track2-hls    two.mkv    hls 0 1
sync track2-switch two.mkv    jump 6 1
SYNC_SKIP="10.06 20.12" sync holes-hls  holes.mkv hls 0
SYNC_SKIP="10.06 20.12" sync holes-seek holes.mkv jump 7
SYNC_SKIP="10.06 20.12" sync holes-prog holes.mkv prog 0
# A step under the 10.7 ms of one DTS frame: 8 ms each.
SYNC_SKIP="10 20" sync overlap-hls overlap.mkv hls 0
# Drift is followed in steps of a little over 5 ms.
TOL=12 sync drift-hls drift.mkv hls 0
# The truth here is the untouched file's audio, not the noisy stamps.
REF=dts.mkv sync jitter-hls jitter.mkv hls 0
[ "$fail" = 0 ] && echo "dts_tpk_sincronia: ok"
exit "$fail"
