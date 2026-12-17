#!/bin/bash
# Regressao da mascara de segredos do log na tela (tests/registro_mascara.c).
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-regmascara.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -Itests -ffunction-sections -fdata-sections
       $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"))
linker=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then linker=-Wl,-dead_strip; fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -DREGISTRO_TESTE -DNV_VERSAO='"9.9.9-teste"' \
  tests/registro_mascara.c $linker -o "$dir/teste" 2>"$dir/cc.log" || { cat "$dir/cc.log"; exit 1; }
"$dir/teste"
echo "registro_mascara.sh: ok"
