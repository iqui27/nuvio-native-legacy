#!/bin/bash
# A linha de falas e o ponto na fonte nova (src/pontofalas.c): legref e pontoleg
# de verdade sobre um MKV montado no teste, com leitor e relogio falsos.
#   bash tests/pontofalas.sh     SANITIZE=1 (ASan/UBSan)     SANITIZE=thread
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d "$TMPDIR/nuvio-pontofalas.XXXXXX")
trap 'rm -rf "$D"' EXIT
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all) ;;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
cc ${flags[@]+"${flags[@]}"} -Isrc -O2 -g -Wall -Wextra -Werror -c src/pontofalas.c -o "$D/pontofalas.o"
# o alinhador passa pelo teste, para segurar a conta no meio (corrida e teto)
cc ${flags[@]+"${flags[@]}"} -Isrc -O2 -g -Wall -Wextra -Werror -Dautosync_alinhar=pf_alinhar_teste -c src/pontoleg.c -o "$D/pontoleg.o"
cc ${flags[@]+"${flags[@]}"} -Isrc -O2 -g -Wall -Wextra "$D/pontofalas.o" "$D/pontoleg.o" tests/pontofalas.c \
  src/legref.c src/autosync.c src/legenda.c src/asssinais.c src/assrender.c src/assperf.c src/asspeso.c src/assfios.c \
  -pthread -lm -o "$D/teste"
"$D/teste"
echo "pontofalas ok"
