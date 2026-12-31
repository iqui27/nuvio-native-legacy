#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-cenasensivel.XXXXXX")
trap 'rm -f "$bin"' EXIT
cc -std=c99 -Wall -Wextra -Werror -Isrc src/cenasensivel.c tests/cenasensivel.c -o "$bin"
"$bin"
