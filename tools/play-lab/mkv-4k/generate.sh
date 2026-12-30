#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
if [ -e source.mkv ]; then
    echo "source.mkv já existe. Use outra pasta para gerar uma nova amostra." >&2
    exit 1
fi
tmp="source.$$.part"
trap 'rm -f "$tmp"' EXIT
# 48 s at a maximum 12 Mbit/s gives ample space under 90 MiB.
nice -n 10 ffmpeg -hide_banner -loglevel error -nostdin -n -filter_threads 2 \
    -f lavfi -i 'testsrc2=size=3840x2160:rate=24:duration=48' \
    -f lavfi -i 'anullsrc=sample_rate=48000:channel_layout=stereo' \
    -vf 'drawbox=x=0:y=ih*0.26:w=iw/3:h=ih*0.48:c=0x00ffff:t=fill,drawbox=x=iw/3:y=ih*0.26:w=iw/3:h=ih*0.48:c=0xff00ff:t=fill,drawbox=x=iw*2/3:y=ih*0.26:w=iw/3:h=ih*0.48:c=0xffff00:t=fill' \
    -c:v libx264 -threads:v 3 -preset veryfast -crf 22 -g 24 -keyint_min 24 -sc_threshold 0 \
    -maxrate 12M -bufsize 12M -profile:v high -level:v 5.1 -pix_fmt yuv420p \
    -color_range tv -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
    -c:a aac -threads:a 1 -ar 48000 -ac 2 -b:a 128k -metadata:s:a:0 language=eng \
    -t 48 -map_metadata -1 -write_crc32 0 -f matroska "$tmp"
test "$(wc -c < "$tmp")" -lt 94371840
mv "$tmp" source.mkv
du -h source.mkv
