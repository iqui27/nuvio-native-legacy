#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f09-c4-pedido.XXXXXX")
trap 'rm -rf "$work"' EXIT

flags=(-std=gnu11 -Wall -Wextra -Werror -Wno-format-truncation -Wno-unused-parameter -O1 -g -Isrc)
if [[ $(uname -s) == Linux ]]; then flags+=(-DNV_LINUX_DESKTOP); fi
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:abort_on_error=1}"
  export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
fi
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  cflags=$(pkg-config --cflags sdl2)
  libs=$(pkg-config --libs sdl2)
else
  cflags=$(sdl2-config --cflags)
  libs=$(sdl2-config --libs)
fi
read -r -a sdl_cflags <<< "$cflags"
read -r -a sdl_libs <<< "$libs"
if [[ $(uname -s) == Darwin && -d /opt/homebrew/include/SDL2 ]]; then
  sdl_cflags+=(-I/opt/homebrew/include)
fi
"${CC:-cc}" "${flags[@]}" "${sdl_cflags[@]}" tests/f09_c4_pedido.c src/ponteiro.c \
  src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c "${sdl_libs[@]}" -lm -o "$work/pedido"
"$work/pedido"
"${CC:-cc}" "${flags[@]}" "${sdl_cflags[@]}" tests/juntos_ui_onda0.c src/ponteiro.c \
  "${sdl_libs[@]}" -lm -o "$work/onda0"
"$work/onda0"
