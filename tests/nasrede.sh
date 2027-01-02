#!/bin/bash
# Procurar NAS na rede (mDNS).   bash tests/nasrede.sh
set -eu
cd "$(dirname "$0")/.."
b="$(mktemp "${TMPDIR:-/tmp}/nuvio-nasrede.XXXXXX")"; trap 'rm -f "$b"' EXIT
cc tests/nasrede.c src/nasrede.c -Isrc -o "$b" -O1 -g -fsanitize=address,undefined
"$b"
