#!/bin/bash
# Movimento Nuvio: molas de src/motion_nuvio.h.
set -eu
cd "$(dirname "$0")/.."
t=$(mktemp "${TMPDIR:-/tmp}/nuvio-motion.XXXXXX")
trap 'rm -f "$t"' EXIT
cc -std=c99 -Wall -Wextra -Werror tests/motion_nuvio.c -o "$t" -lm
"$t"
