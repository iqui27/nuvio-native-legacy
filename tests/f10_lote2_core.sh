#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/f10-lote2.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -Wall -Wextra -Werror -O1 -g -Isrc)
if [[ ${SANITIZE:-0} == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi
"${CC:-cc}" "${flags[@]}" tests/f10_lote2_core.c src/juntosmotor.c src/juntosproto.c src/juntossync.c src/js.c -lm -o "$work/core"
"$work/core"
