#!/bin/bash
# Focused regression for Trakt nMinhas/minhas[] isolation across profile switches.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-listas-minhas.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc="${CC:-cc}"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Isrc -pthread)
if [ -d /opt/homebrew/include ]; then
  flags+=(-I/opt/homebrew/include)
fi
if command -v sdl2-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
elif command -v pkg-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(pkg-config --cflags sdl2))
fi
if "$cc" -v 2>&1 | grep -qi 'gcc version'; then
  flags+=(-Wno-format-truncation -Wno-unused-result -Wno-misleading-indentation -Wno-restrict)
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
"$cc" "${flags[@]}" tests/listas_minhas_perfil.c src/listas.c src/js.c -o "$dir/teste"
"$dir/teste"
