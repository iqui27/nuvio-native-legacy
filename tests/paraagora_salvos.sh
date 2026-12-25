#!/bin/bash
# Salvos do Explorar da TV: ordem, filme e serie. Ver tests/paraagora_salvos.c.
#   bash tests/paraagora_salvos.sh
set -eu
cd "$(dirname "$0")/.."
morto=(-Wl,-dead_strip)
[ "$(uname -s)" = Darwin ] || morto=(-Wl,--gc-sections)
read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-paraagora-salvos.XXXXXX")"
trap 'rm -f "$bin"' EXIT
"${CC:-cc}" -O1 -g -Isrc "${sdl[@]}" -D_DEFAULT_SOURCE -ffunction-sections -fdata-sections -w \
  tests/paraagora_salvos.c "${morto[@]}" -lm -o "$bin"
"$bin"
