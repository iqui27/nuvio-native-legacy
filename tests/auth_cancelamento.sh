#!/bin/bash
# Cancelamento de Simkl e Trakt com respostas em memória.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-auth-cancelamento.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
export TMPDIR="$work" NUVIO_DADOS="$work" NV_T_DIR="$work"
flags=(-std=gnu11 -D_GNU_SOURCE -O1 -g -Isrc -Itests -pthread -Wall
       -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
       -ffunction-sections -fdata-sections -Wno-deprecated-declarations)
gc=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
testar() {
  local alvo=$1
  shift
  "${CC:-cc}" "${flags[@]}" "$@" "$gc" -lm -o "$work/$alvo"
  "$work/$alvo" | tail -1
}
for fonte in TRAKT SIMKL; do
  testar "vinculo-$fonte" "-DTESTAR_$fonte" tests/auth_cancelamento.c \
    src/credfio.c src/js.c src/jsw.c
done
