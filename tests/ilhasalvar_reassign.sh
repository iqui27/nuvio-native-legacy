#!/bin/sh
# Prova offline da reassinatura recuperavel da fila remota de Salvos.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-ilhasalvar-reassign"
flags="-ffunction-sections -fdata-sections"
if [ "${SANITIZE:-0}" = 1 ]; then
  flags="$flags -fsanitize=address,undefined -fno-omit-frame-pointer"
fi
cc $flags -Isrc -O1 -g -Wall -Wextra -Wno-unused-parameter \
  -c src/ilhasalvar.c -o "${out}-ilhasalvar.o"
cc $flags -Isrc -O1 -g -Wall -Wextra -Wno-unused-parameter \
  tests/ilhasalvar_reassign.c "${out}-ilhasalvar.o" \
  -Wl,--gc-sections -o "$out"
"$out"
