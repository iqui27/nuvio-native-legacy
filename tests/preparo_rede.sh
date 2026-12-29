#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-preparo-rede.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [ "$(uname)" = Darwin ]; then
  inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  read -r -a inc <<< "$(pkg-config --cflags sdl2)"
  linker=(-Wl,--gc-sections)
fi
flags=(-std=gnu11 -O1 -g -Isrc -pthread -ffunction-sections -fdata-sections
       -DNV_PERFIL_SESSAO_FORTE "${inc[@]}")
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
# A ponte JNI nao e necessaria para exercitar o observador real.
"${CC:-cc}" "${flags[@]}" -c src/redemarca.c -o "$dir/rede.o"
"${CC:-cc}" "${flags[@]}" -DNV_ANDROID -DNV_PREPARO_REDE_TESTE tests/preparo_rede.c \
  src/streams.c "$dir/rede.o" "${linker[@]}" -lm -o "$dir/teste"
"$dir/teste"
