#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Trilha 1B (Fluxo 05): Player ao vivo, Timeshift T9, D-06 USB e Lembrete E-04/T10.
#   bash tests/f05_1b_liveplayer.sh
#   CC=clang SANITIZE=1 bash tests/f05_1b_liveplayer.sh
set -euo pipefail
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Isrc -ffunction-sections -fdata-sections)
if command -v sdl2-config >/dev/null 2>&1; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags))
else
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
if [ "$(uname -s)" = Darwin ]; then
  linkflags=(-Wl,-dead_strip)
else
  linkflags=(-Wl,--gc-sections)
fi
sdl_libs=()
if command -v sdl2-config >/dev/null 2>&1; then
  # shellcheck disable=SC2207
  sdl_libs=($(sdl2-config --libs))
else
  sdl_libs=(-L/opt/homebrew/lib -lSDL2)
fi
w=$(mktemp -d "${TMPDIR}/nuvio-f05-1b.XXXXXX")
trap 'rm -rf "$w"' EXIT
"$CC" "${flags[@]}" tests/f05_1b_liveplayer.c src/guialembrete.c src/lembrete.c src/aovivoui.c \
  "${linkflags[@]}" "${sdl_libs[@]}" -lm -o "$w/f05_1b_liveplayer"
"$w/f05_1b_liveplayer"
