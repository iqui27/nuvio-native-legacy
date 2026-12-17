#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dvr-corrompido.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados"
cc -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation \
  -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all \
  -Isrc tests/dvr_corrompido.c src/dvr.c src/dados.c src/parear.c src/js.c \
  -o "$work/dvr-corrompido" -pthread
NUVIO_DADOS="$work/dados" ASAN_OPTIONS=detect_leaks=1 "$work/dvr-corrompido"
