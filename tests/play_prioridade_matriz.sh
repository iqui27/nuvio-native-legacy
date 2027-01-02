#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-play-prioridade.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -Wno-unused-function
       -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
  linker=(-Wl,--gc-sections)
fi
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
"${CC:-cc}" "${flags[@]}" -DMATRIZ_WORKER -c tests/play_prioridade_matriz.c -o "$dir/worker.o"
"${CC:-cc}" "${flags[@]}" tests/play_prioridade_matriz.c "$dir/worker.o" \
  src/fontefalha.c src/fonteauto.c src/limpa.c src/dobra.c src/fontenota.c src/linguas.c \
  src/fontefiltro.c tests/farol_ev_stub.c src/farolacao_fonte.c src/fonteantecipa.c \
  "${linker[@]}" -lm -o "$dir/teste"
"$dir/teste" "$dir" | awk '/^PRIO /'
