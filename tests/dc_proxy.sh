#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/dc_proxy.XXXXXX")
trap 'rm -f "$bin"' EXIT
"${CC:-cc}" -std=c11 -D_FILE_OFFSET_BITS=64 -Wall -Wextra -Werror -O1 -g \
  -pthread -fsanitize=address,undefined -fno-sanitize-recover=all \
  -fno-omit-frame-pointer tests/dc_proxy.c \
  src/experimental/dc_prefixo.c src/experimental/dc_seek.c src/experimental/dc_proxy.c \
  -o "$bin"
"$bin"
