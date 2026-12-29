#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
work=$(mktemp -d "${TMPDIR:-/tmp}/play-lab-cmsd.XXXXXX")
trap 'rm -f "$work/cmsd"; rmdir "$work"' EXIT
cc -std=c11 -O1 -Wall -Wextra -Werror -Isrc -pthread \
  tools/play-lab/cmsd.c src/streamfit.c src/vazao.c -lm -o "$work/cmsd"
"$work/cmsd"
