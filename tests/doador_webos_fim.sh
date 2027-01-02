#!/bin/bash
# The LG donor at the end of the converted session (tests/doador_webos_fim.c),
# over the real FFmpeg structures, and video.c pararSessao clearing it right
# after the converter closes. No network, no media file.
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
o=$(mktemp -d "$TMPDIR/nuvio-doador-webos-fim.XXXXXX")
trap 'rm -rf "$o"' EXIT
python3 - <<'PY'
import re
from pathlib import Path
v = Path('src/video.c').read_text()
i = v.index('static void pararSessao(void) {')
corpo = v[i:v.index('\n}\n', i)]
fecha = corpo.index('dts_playback_close(antigoDts);')
limpa = corpo.index('doaw_limpar();')
assert limpa > fecha, 'pararSessao: doaw_limpar must follow the converter close'
assert re.search(r'dtsSessao = NULL;\s*\n\s*if \(antigoDts\) dts_playback_close\(antigoDts\);\s*\n\s*doaw_limpar\(\);', corpo)
print('ok    pararSessao clears the LG donor right after the converter closes')
PY
san=""
if [ "${SANITIZE:-0}" = 1 ]; then san="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
cc -std=gnu11 -O1 -g -Wall -Wextra -DNV_WEBOS -DNV_DTS_FFMPEG $san -Isrc \
  tests/doador_webos_fim.c src/dts/doador_webos.c \
  $(pkg-config --cflags --libs libavformat libavcodec libavutil) -pthread -lm -o "$o/t"
"$o/t"
