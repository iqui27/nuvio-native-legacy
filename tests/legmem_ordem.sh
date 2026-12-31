#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legmem-ordem.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=gnu11 -O1 -g -Isrc -Itests -pthread -ffunction-sections -fdata-sections
       -Wall -Wextra -Wno-unused-function -Wno-missing-field-initializers)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  gc=-Wl,-dead_strip
else
  gc=-Wl,--gc-sections
fi
# Exercita também os ramos de seleção de TV, sem SDK nem player físico.
case "${LEGMEM_ALVO:-}" in
  tpk) flags+=(-DNV_TPK) ;;
  webos) flags+=(-DNV_WEBOS) ;;
  '') if [ "$(uname -s)" != Darwin ]; then flags+=(-DNV_LINUX_DESKTOP); fi ;;
  *) echo "LEGMEM_ALVO inválido" >&2; exit 2 ;;
esac
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk[@]}")
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
"${CC:-cc}" "${flags[@]}" tests/legmem_ordem.c "$gc" -lm -o "$dir/t"
"$dir/t"
