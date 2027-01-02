#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Contratos numericos e geometricos de movimento do Fluxo 05 (src/f05_mov.h).
# C99 puro, 0 SDL: roda com CC=cc ou CC=clang e opcionalmente SANITIZE=1.
#
#   bash tests/f05_mov.sh
#   CC=clang SANITIZE=1 bash tests/f05_mov.sh
set -eu
cd "$(dirname "$0")/.."
cc_bin="${CC:-cc}"
flags=(-std=c99 -Wall -Wextra -Werror -pedantic -O2 -g)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
out="$TMPDIR/nuvio-f05-mov-tests"
"$cc_bin" "${flags[@]}" ${NUVIO_CFLAGS:-} tests/f05_mov.c -Isrc -lm -o "$out"

ref_dir="${F05_REF_DIR:-/home/ubuntu/nuvio-provas-oracle/fluxo05/ref}"
args=()
if [ -f "$ref_dir/curvas.csv" ]; then
  args+=(--live-csv "$ref_dir/curvas.csv")
fi
if [ -f "$ref_dir/vod/curvas.csv" ]; then
  args+=(--vod-csv "$ref_dir/vod/curvas.csv")
fi
"$out" ${args[@]+"${args[@]}"}
