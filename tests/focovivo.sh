#!/bin/bash
# O foco de cada item acende no lugar (src/focovivo.h).
set -euo pipefail
cd "$(dirname "$0")/.."
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
${CC:-cc} -Wall -Wextra -Isrc tests/focovivo.c -lm -o "$t/t" && "$t/t"
