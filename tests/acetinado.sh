#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-acetinado.XXXXXX"); trap 'rm -rf "$D"' EXIT
${CC:-cc} -O1 -Wall -Wno-misleading-indentation -Isrc tests/acetinado.c -o "$D/t" -lm && "$D/t"
