#!/bin/bash
# A vaga de um perfil removido nao passa nada ao perfil seguinte. Sem SDL/rede.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-perfilvaga-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname -s)" = Darwin ]; then gc=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup); else gc=(-Wl,--gc-sections); fi
"${CC:-cc}" ${flags[@]+"${flags[@]}"} src/perfilvaga.c src/diario.c src/diarionomes.c src/jsw.c src/dados.c \
  tests/perfilvaga.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections \
  "${gc[@]}" -o "$tmp/t" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -pthread
mkdir "$tmp/casa"
HOME="$tmp/casa" XDG_DATA_HOME="$tmp/casa" "$tmp/t"
