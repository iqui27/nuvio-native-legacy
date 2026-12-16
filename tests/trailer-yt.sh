#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
"${CC:-cc}" -O1 -g -std=gnu11 -Wall -Wextra -Werror -DTRAILERYT_SO_PARSER -Isrc \
  tests/trailer-yt.c src/traileryt.c src/js.c -o "$scratch/trailer-yt"
"$scratch/trailer-yt"
