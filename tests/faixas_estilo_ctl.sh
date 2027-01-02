#!/bin/bash
# Estilo tab controls. See tests/faixas_estilo_ctl.c.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-faixas-canal.XXXXXX")
trap 'rm -rf "$work"' EXIT
linker=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then linker=-Wl,-dead_strip; fi
san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
for defs in "" "-DNV_ASS_NOVO"; do
  cc ${san[@]+"${san[@]}"} $defs tests/faixas_estilo_ctl.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -std=gnu11 -O1 -g -ffunction-sections -fdata-sections "$linker" \
    -Wall -Wextra -Wno-unused-function -Wno-macro-redefined -o "$work/t" -lm
  "$work/t"
done
