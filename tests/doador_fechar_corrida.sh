#!/bin/bash
# Back (doa_fechar) racing the donor's "not offered" teardown (doador_tpk.c,
# PR #1072 P1): the real session code over a fake reader that times both
# sides (tests/doador_fechar_corrida.c). SANITIZE=1: ASan + UBSan; TSAN=1:
# ThreadSanitizer (the address space must allow it: no ASLR personality
# change blocked by the container).
set -eu
cd "$(dirname "$0")/.."
if ! pkg-config --exists libavformat libavcodec libswresample libavutil; then
  echo "doador_fechar_corrida: skipped (no FFmpeg development libraries)"
  exit 0
fi
if ! command -v ffmpeg >/dev/null; then
  echo "doador_fechar_corrida: skipped (needs the ffmpeg CLI for its fixture)"
  exit 0
fi
read -ra avflags <<< "$(pkg-config --cflags libavformat libavcodec libswresample libavutil)"
read -ra avlibs <<< "$(pkg-config --libs libavformat libavcodec libswresample libavutil)"
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-doador-fechar.XXXXXX")
trap 'rm -rf "$work"' EXIT
ffmpeg -v error -f lavfi -i testsrc2=s=64x64:r=24 -f lavfi -i "sine=f=440:r=48000" -t 4 \
  -map 0:v -map 1:a -c:v libx264 -preset ultrafast -g 24 -pix_fmt yuv420p -c:a aac -ac 2 "$work/f.mkv"
flags=()
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [[ ${TSAN:-0} == 1 ]]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
${CC:-cc} "${flags[@]}" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-misleading-indentation \
  -DNV_TPK -DNV_DTS_FFMPEG "${avflags[@]}" -Isrc \
  tests/doador_fechar_corrida.c src/dts/doador_tpk.c \
  "${avlibs[@]}" -lm -lpthread -o "$work/test"
rc=0
"$work/test" "$work/f.mkv" "${DOADOR_FECHAR_VOLTAS:-150}" > "$work/log" 2>&1 || rc=$?
grep -E '^(ok|FAIL)' "$work/log" || true
if [ "$rc" != 0 ]; then
  echo "--- last lines"
  grep -vE '^\[doador\]' "$work/log" | tail -60
  echo "doador_fechar_corrida: FAIL (exit $rc)"
  exit 1
fi
echo "doador_fechar_corrida: ok"
