#!/bin/bash
# Unit test for MDBList Library tab cache invalidation and generation bumping
# on API key change, removal, fallback, and session reset (in-memory only).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mdb-inval.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc="${CC:-cc}"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Isrc -pthread)
flags+=(-I/opt/homebrew/include)
if command -v sdl2-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
elif command -v pkg-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(pkg-config --cflags sdl2))
fi
if "$cc" --version 2>/dev/null | grep -qi 'gcc'; then
  flags+=(-Wno-format-truncation -Wno-unused-result -Wno-misleading-indentation)
fi
flags+=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-Wl,-dead_strip)
else
  flags+=(-ldl -Wl,--gc-sections)
fi
if [ "${SANITIZE:-${NV_SANITIZERS:-0}}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
"$cc" "${flags[@]}" tests/mdblist_tab_invalidation.c src/extras.c src/notasfontes.c src/js.c \
  -o "$dir/teste"
"$dir/teste"
