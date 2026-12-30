#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonteia-qualidade.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -O0 -g -Isrc -pthread -Wall -Wextra
       -Wno-unused-function -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP
       -DNV_PLAYHISTORICO_TESTE -DAQUECER_TESTE)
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
cc "${flags[@]}" tests/fonteia_qualidade.c src/playhistorico.c src/aquecer.c src/vazao.c \
  src/fontefalha.c src/fonteauto.c src/fonteantecipa.c \
  src/limpa.c src/dobra.c src/fontenota.c src/linguas.c src/fontefiltro.c \
  tests/farol_ev_stub.c src/farolacao_fonte.c "${linker[@]}" -lm -o "$dir/teste"
# --exigir-mesmo-corte reproduz a lacuna da troca após 404, com todas as
# sondas concluídas. fonteparalela.c entra pelo teste para controlar os fios.
"$dir/teste" "$@"
