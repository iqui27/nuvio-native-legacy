#!/bin/bash
# Build only local synthetic test assets. No external URL or device access.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
assets=apk/app/src/main/assets
mkdir -p "$assets"

# Use the same script as the HTTP benchmark for the reference.
if [ ! -f source.mkv ]; then bash generate.sh; fi
if [ ! -f "$assets/avc.mkv" ]; then ln source.mkv "$assets/avc.mkv"; fi
cmp -s source.mkv "$assets/avc.mkv"
for target in avc.mp4 hevc.mkv avc_nob.mkv; do
    if [ -e "$assets/$target" ]; then
        echo "Saída preexistente em $assets/$target" >&2
        exit 1
    fi
done

date -u '+%FT%TZ remux_start'
nice -n 15 ffmpeg -hide_banner -loglevel error -nostdin -n -i source.mkv \
    -map 0:v:0 -map 0:a:0 -c copy -map_metadata -1 -movflags +faststart \
    -video_track_timescale 24000 "$assets/avc.mp4"

bars='drawbox=x=0:y=ih*0.26:w=iw/3:h=ih*0.48:c=0x00ffff:t=fill,drawbox=x=iw/3:y=ih*0.26:w=iw/3:h=ih*0.48:c=0xff00ff:t=fill,drawbox=x=iw*2/3:y=ih*0.26:w=iw/3:h=ih*0.48:c=0xffff00:t=fill'
encode() {
    local name=$1
    shift
    date -u "+%FT%TZ ${name}_start"
    nice -n 15 ffmpeg -hide_banner -loglevel error -nostdin -n -filter_threads 2 \
        -f lavfi -i 'testsrc2=size=3840x2160:rate=24:duration=48' \
        -f lavfi -i 'anullsrc=sample_rate=48000:channel_layout=stereo' \
        -vf "$bars" "$@" -preset veryfast -crf 22 -g 24 -keyint_min 24 -sc_threshold 0 \
        -maxrate 12M -bufsize 12M -pix_fmt yuv420p \
        -color_range tv -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
        -c:a aac -threads:a 1 -ar 48000 -ac 2 -b:a 128k -metadata:s:a:0 language=eng \
        -t 48 -map_metadata -1 -write_crc32 0 -f matroska "$assets/$name.mkv"
    date -u "+%FT%TZ ${name}_done"
}
encode avc_nob -c:v libx264 -threads:v 3 -bf 0 -profile:v high -level:v 5.1
encode hevc -c:v libx265 -threads:v 2 -profile:v main \
    -x265-params 'pools=2:frame-threads=1:lookahead-threads=1:log-level=error:level-idc=5.1:keyint=24:min-keyint=24:scenecut=0:open-gop=0'
du -sh "$assets"
