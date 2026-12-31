#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-proximopreparo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
if [ "$(uname)" = Darwin ]; then inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else read -r -a inc <<< "$(pkg-config --cflags sdl2)"; fi
flags=(-std=gnu11 -DNV_ANDROID -DNV_PERFIL_SESSAO_FORTE -O1 -g -Isrc -pthread -Wall -Wextra)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" "${inc[@]}" tests/proximopreparo.c -o "$dir/teste"
"$dir/teste"
