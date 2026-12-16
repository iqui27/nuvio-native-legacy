#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
sdl_flags=("-I/opt/homebrew/include" "-I/opt/homebrew/include/SDL2")
gl_flags=("-framework" "OpenGL")
if [ "$(uname -s)" != Darwin ]; then
  if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
    read -ra sdl_flags <<<"$(pkg-config --cflags sdl2)"
  else
    sdl_flags=("-I/usr/include/SDL2")
  fi
  gl_flags=("-lGL" "-lm")
fi
out="${TMPDIR:-/tmp}/nuvio-gpunivel-lowspec"
trap 'rm -f "$out"' EXIT
cc src/gpunivel.c src/perfiltv.c tests/gpunivel_lowspec.c -Isrc -o "$out" \
  -DNV_GPUN_TESTE -DNV_WEBOS -O1 -g -Wall -Wextra -Wno-deprecated-declarations \
  "${sdl_flags[@]}" "${gl_flags[@]}"
"$out"
