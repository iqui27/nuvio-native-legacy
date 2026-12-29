#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-equipamentos.XXXXXX")"
trap 'rm -f "$bin"' EXIT
${CC:-cc} -std=gnu11 -O1 -g -Wall -Wextra -Werror -DEQUIP_SEM_SDL \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Isrc src/equipamentos.c tests/equipamentos.c -lm -o "$bin"
"$bin"
