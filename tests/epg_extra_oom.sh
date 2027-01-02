#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-epg-extra-oom.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -ffunction-sections -fdata-sections -O1 -g -Wall -Wextra -Werror -Isrc)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/epg_extra_oom.c src/xmltv.c -lz -lpthread -o "$work/test"
"$work/test" "$work/data-controle" 0
for falha in -2 -1 1 2 3; do
  "$work/test" "$work/data-falha-$falha" "$falha"
done
