#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-psparede-pin.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -Isrc \
  tests/psparede_pin_privacidade.c -o "$dir/teste"
"$dir/teste"
