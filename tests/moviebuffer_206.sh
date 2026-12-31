#!/bin/sh
# Linux host A/B. The experimental patch is never applied to the checkout.
set -eu
umask 077
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/moviebuffer-206.XXXXXXXX")
trap 'rm -r -- "$tmp"' EXIT
mkdir -p "$tmp/src/dts"
cp src/rede.c src/rede.h "$tmp/src/"
cp src/dts/dts_engine.c "$tmp/src/dts/"
patch -s -f -F0 -p1 -d "$tmp" < tests/moviebuffer_206.patch
build() {
  "${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror -Wno-misleading-indentation -O2 \
    -DNV_DTS_FFMPEG -DNV_DTS_WEBOS_RECOVERY -Isrc -Isrc/dts \
    src/moviebuffer.c "$1/dts/dts_engine.c" "$1/rede.c" src/redeurl.c \
    tests/moviebuffer_daemon.c -o "$tmp/$2" -Wl,--start-group \
    -lavformat -lavcodec -lswresample -lavutil -Wl,--end-group -lz -lm -lpthread -ldl
}
build src base
build "$tmp/src" early
export NO_PROXY=localhost,127.0.0.1 no_proxy=localhost,127.0.0.1
python3 -B tests/moviebuffer_206.py "$tmp/base" "$tmp/early" "${1:-1}"
