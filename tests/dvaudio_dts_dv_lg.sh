#!/bin/bash
# End-to-end test of PR #948 DV/DTS audio selection + real dts_playback worker.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dvaudio-dts-dv-lg.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
flags=(-std=c11 -D_DEFAULT_SOURCE -DNV_DTS_WEBOS_RECOVERY -O1 -g
  -ffunction-sections -fdata-sections -Isrc -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = "Darwin" ]; then
  gc=(-Wl,-dead_strip -framework OpenGL)
else
  gc=(-Wl,--gc-sections -lGLESv2)
fi
cc "${flags[@]}" \
  tests/dvaudio_dts_dv_lg.c src/dts/dts_playback.c \
  src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c src/audioescolha.c \
  src/webosver.c src/cacheboost.c src/audioext.c \
  src/farolanel.c src/farolerro.c src/fontesonda.c \
  "${gc[@]}" "${sdl[@]}" -lz -ldl -pthread -lm -o "$dir/test"
"$dir/test"
