#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-webos-lowspec.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc -std=c11 -D_DEFAULT_SOURCE -DNV_WEBOS -D_FILE_OFFSET_BITS=64 \
  -Wall -Wextra -Werror -Wno-unused-function \
  -Isrc -pthread tests/webos_lowspec.c src/perfiltv.c -o "$work/test"
"$work/test" "$work"
