#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dts-p2ap2b.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
PREFIX="${NUVIO_DTS_FFMPEG_PREFIX:-${TMPDIR:-/tmp}/nuvio-dts-ffmpeg}"
if [ -f "$PREFIX/lib/libavformat.a" ]; then
  INC="-I$PREFIX/include"
  LIB="-L$PREFIX/lib"
  AV_LIBS="-lavformat -lavcodec -lswresample -lavutil -lz"
else
  INC="$(pkg-config --cflags libavformat libavcodec libswresample libavutil)"
  LIB=""
  AV_LIBS="$(pkg-config --libs libavformat libavcodec libswresample libavutil) -lz"
fi
SAN=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
fi
# shellcheck disable=SC2086
${CC:-cc} -std=gnu11 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-unused-function -Wno-misleading-indentation \
  $SAN -DNV_DTS_FFMPEG $INC -Isrc \
  tests/dts_p2a_p2b_unit.c src/rede.c src/redeurl.c -o "$TMP/unit" \
  $LIB $AV_LIBS -lm -lpthread -ldl
"$TMP/unit"
