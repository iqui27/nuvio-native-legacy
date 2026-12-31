#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-play-disponibilidade.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O0 -g0 -Isrc -pthread -Wall -Wextra -Wno-unused-function -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  linker=(-Wl,--gc-sections)
  if pkg-config --exists sdl2; then
    read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
    flags+=("${sdk[@]}")
  fi
fi
if [ -n "${CFLAGS:-}" ]; then read -r -a extra <<< "$CFLAGS"; flags+=("${extra[@]}"); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -std=c11 -D_POSIX_C_SOURCE=200809L -DNV_LINUX_DESKTOP \
  tests/play_disponibilidade.c src/fontefalha.c src/fonteauto.c src/limpa.c src/dobra.c \
  src/fontenota.c src/linguas.c src/fontefiltro.c tests/farol_ev_stub.c src/farolacao_fonte.c \
  "${linker[@]}" -lm -o "$dir/worker"
"$dir/worker"
cc "${flags[@]}" -Dtime=debrid_test_time -DDEBRID_TB_PLANO_SEM_FIO -Wno-deprecated-declarations \
  src/debrid.c src/farolanel.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c \
  src/linguas.c src/js.c src/redeurl.c tests/play_disponibilidade_tb.c \
  "${linker[@]}" -lm -o "$dir/torbox"
"$dir/torbox"
