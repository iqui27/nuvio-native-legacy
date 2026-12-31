#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legpre.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  gc=-Wl,-dead_strip
else
  flags+=(-DNV_LINUX_DESKTOP)
  gc=-Wl,--gc-sections
fi
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
python3 - "$work/fonte.h" <<'PY'
from pathlib import Path
import sys
s = Path('src/player.c').read_text()
a = s.index('void player_definir_fonte(')
b = s.index('\n}\n', a)
Path(sys.argv[1]).write_text(s[a:b + 3])
PY
"${CC:-cc}" "${flags[@]}" tests/legpre.c src/legenda.c src/assrender.c src/assperf.c src/asspeso.c src/assfios.c -I"$work" \
  -Isrc -Itests -std=gnu11 -g -O1 -pthread -lm -ffunction-sections -fdata-sections "$gc" \
  -Wall -Wextra -Wno-unused-function -Wno-missing-field-initializers \
  -o "$work/t"
"$work/t"
