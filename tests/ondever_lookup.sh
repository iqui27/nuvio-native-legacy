#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ondever-lookup.XXXXXX")
trap 'rm -rf "$work"' EXIT
read -r -a flags <<< "-Isrc -std=gnu11 -pthread -Wall -Wextra -Wno-unused-function ${NV_CFLAGS:-} -UNDEBUG"
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  # Linux host builds must not pull in the webOS video_luna bridge.
  flags+=(-DNV_LINUX_DESKTOP)
  if pkg-config --exists sdl2 2>/dev/null; then
    read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
    flags+=("${sdk[@]}")
  fi
fi
cc tests/ondever_lookup.c src/js.c "${flags[@]}" -o "$work/test"
"$work/test"
cc tests/ondever_lookup.c src/js.c "${flags[@]}" -UNV_LINUX_DESKTOP -DNV_TPK -o "$work/tpk-test"
"$work/tpk-test"
