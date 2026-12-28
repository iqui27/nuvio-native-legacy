#!/bin/bash
# Fluxo 00. Serviços, cancelamento de QR e retomada com respostas em memória.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-estreia-biblioteca.XXXXXXXX")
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
testar biblioteca src/estreia21_biblioteca.c src/comecarregra.c tests/estreia21_biblioteca.c
testar conta src/sync.c tests/stub_contapend.c src/catordem.c src/catordemcache.c \
  src/contacache.c src/js.c src/jsw.c tests/estreia21_biblioteca_sync.c
for fonte in TRAKT SIMKL; do
  testar "vinculo-$fonte" "-DTESTAR_$fonte" tests/estreia21_biblioteca_vinculo.c \
    src/credfio.c src/js.c src/jsw.c
  if [ "$fonte" = TRAKT ]; then
    deps=(src/trakt.c tests/stub_fichameta.c src/metaprov.c)
  else
    deps=(src/simkl.c src/simklbib.c src/traktscrobble.c)
  fi
  testar "retomada-$fonte" "-DTESTAR_$fonte" "${deps[@]}" src/metaep.c src/js.c \
    tests/estreia21_biblioteca_retomada.c
done
