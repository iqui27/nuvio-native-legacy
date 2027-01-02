#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

flags=(-std=gnu11 -O1 -g -Wall -Wextra -Werror -Isrc -ffunction-sections -fdata-sections)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi
if pkg-config --exists sdl2 2>/dev/null; then
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
elif [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/usr/local/include)
fi
linker=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then linker=-Wl,-dead_strip; fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-template.XXXXXX")
trap 'rm -rf "$work"' EXIT

"${CC:-cc}" "${flags[@]}" tests/aio_template_merge.c src/aiostreams.c src/aiojson.c \
  src/js.c src/farolacao_addon.c "$linker" -lm -o "$work/test"
"$work/test"
