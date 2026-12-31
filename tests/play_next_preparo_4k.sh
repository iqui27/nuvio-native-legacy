#!/usr/bin/env bash
# Worker real, preferências reais e dados sintéticos descartáveis.
set -euo pipefail
umask 077
ulimit -c 0
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-next-4k.XXXXXXXX")
trap 'rm -r -- "$tmp"' EXIT
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -D_DARWIN_C_SOURCE
       -DNV_LINUX_DESKTOP -O1 -g -Isrc -pthread -Wall -Wextra -Wno-unused-function
       -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wl,-dead_strip)
else
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdl[@]}" -Wl,--gc-sections)
fi
if [[ "${SANITIZE:-0}" == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
cc "${flags[@]}" tests/play_next_preparo_4k.c src/fontepref.c src/fontesmortas.c src/dados.c \
  src/fontefalha.c src/fonteauto.c src/limpa.c src/dobra.c src/fontenota.c src/linguas.c \
  src/fontefiltro.c tests/farol_ev_stub.c src/farolacao_fonte.c -lm -o "$tmp/teste"
mkdir "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/teste" | awk '/^PASS preparo 4K,/{n++; print} END{if (n != 1) exit 1}'
