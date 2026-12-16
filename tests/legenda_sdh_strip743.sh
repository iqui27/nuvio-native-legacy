#!/bin/bash
# #743 strip de texto SDH no parser (ver tests/legenda_sdh_strip743.c).
#   bash tests/legenda_sdh_strip743.sh   SANITIZE=1
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sdh-strip743.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
cc ${flags[@]+"${flags[@]}"} src/assrender.c src/assperf.c src/asspeso.c src/assfios.c src/legenda.c tests/legenda_sdh_strip743.c -Isrc -o "$work/test" -O1 -g -Wall -Wno-deprecated-declarations
"$work/test"
