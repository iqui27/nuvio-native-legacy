#!/usr/bin/env bash
# Politica da qualidade adaptavel sobre redes simuladas. Sem rede nem aparelho.
#   bash tests/qualpolitica.sh     SANITIZE=1 (ASan/UBSan)
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "${TMPDIR:-/tmp}/nv-qualpolitica.XXXXXX"); trap 'rm -rf "$D"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all); fi
"${CC:-cc}" -std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -Werror -O1 -g ${flags[@]+"${flags[@]}"} -Isrc tests/qualpolitica.c src/qualpolitica.c -o "$D/t"
"$D/t"
