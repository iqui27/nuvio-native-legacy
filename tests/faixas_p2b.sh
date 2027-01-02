#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-faixas-p2b.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
SAN=""
if [ "${SANITIZE:-0}" = 1 ]; then
  SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
fi
if [ "$(uname -s)" = Darwin ]; then GC="-Wl,-dead_strip"; else GC="-Wl,--gc-sections"; fi
# shellcheck disable=SC2086
${CC:-cc} $SAN -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-function \
  -DNV_WEBOS -DNV_SHOT_HOOKS -ffunction-sections -fdata-sections \
  -Isrc -Itests/audioext_ui_sdk \
  tests/faixas_p2b.c src/audioext.c src/audioextlista.c src/audioextaddons.c \
  $GC -pthread -lm -o "$TMP/test"
"$TMP/test"
