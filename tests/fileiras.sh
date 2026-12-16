#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Ordem das fileiras da home. Sem SDL e sem rede; os dubles de dados_gravar/
# dados_ler usam arquivos em TMPDIR porque a producao recarrega antes de mutar.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# ${arr[@]+...}: o bash 3.2 do macOS chama "${flags[@]}" de unbound quando o
# vetor esta vazio e set -u esta ligado.
cc ${flags[@]+"${flags[@]}"} -DFIL_TESTE src/fileiras.c tests/dados_ler_estado_stub.c tests/fileiras.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o ${TMPDIR:-/tmp}/nuvio-fileiras-tests -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-fileiras-tests
