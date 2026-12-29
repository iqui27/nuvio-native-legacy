#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-carq.XXXXXX")
trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=gnu11 -Wall -Wextra -g tests/canalarquivo.c src/canalarquivo.c -o "$out/t"
"$out/t"
