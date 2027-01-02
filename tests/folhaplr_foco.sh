#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-folhaplr-foco.XXXXXX")
trap 'rm -rf "$work"' EXIT
gc=-Wl,--gc-sections
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; fi
set --
if [ "${SANITIZE:-0}" = 1 ]; then
  set -- -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
fi
"${CC:-cc}" "$@" -O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-parameter \
  -ffunction-sections -fdata-sections -Isrc -Itests/audioext_ui_sdk \
  tests/folhaplr_foco.c src/folhaplr.c "$gc" -lm -o "$work/test"
"$work/test"
