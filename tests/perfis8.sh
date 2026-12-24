#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Suite Perfis 8/8 (Onda 1 · Trilha A): motor C99 puro (sem SDL), veu GPU e perfilcont Cinema.
set -eu
cd "$(dirname "$0")/.."

CC="${CC:-cc}"

san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

echo "==> [1/3] perfis8 motor puro C99 (sem SDL)"
"$CC" -std=c99 -Wall -Wextra -Werror -pedantic -O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 ${san[@]+"${san[@]}"} \
  src/perfis8.c tests/perfis8.c -lm -o "$TMPDIR/nuvio-perfis8-tests"
"$TMPDIR/nuvio-perfis8-tests"

echo "==> [2/3] perfilcont Cinema (novos campos + retrocompat 7 colunas + PIN)"
"$CC" -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -DP8_TEST_PERFILCONT ${san[@]+"${san[@]}"} \
  src/progresso.c src/perfilcont.c tests/perfis8.c -lm -o "$TMPDIR/nuvio-perfis8-cont-tests"
"$TMPDIR/nuvio-perfis8-cont-tests"

echo "==> [3/3] p8_veu GPU (cadencia <= 20Hz, reduzido/minimos, zero leak)"
"$CC" -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -DP8_TEST_VEU ${san[@]+"${san[@]}"} \
  -DP8_VEU_SINCRONO src/perfis8.c src/p8_veu.c tests/perfis8.c -lm -o "$TMPDIR/nuvio-perfis8-veu-tests"
"$CC" -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -DP8_TEST_VEU -DP8_TEST_VEU_FIO ${san[@]+"${san[@]}"} \
  src/perfis8.c src/p8_veu.c tests/perfis8.c -lm -lpthread -o "$TMPDIR/nuvio-perfis8-veu-fio"
"$TMPDIR/nuvio-perfis8-veu-fio"
"$TMPDIR/nuvio-perfis8-veu-tests"
