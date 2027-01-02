#!/bin/bash
# "Adiar por 7 dias": prazo, relogio errado, perfil, reabertura, progresso intacto.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-cwadiado-tests"
cc -O1 -g -Wall -Wextra -Isrc -Wno-macro-redefined -Wno-deprecated-declarations src/progresso.c tests/cwadiado.c -o "$out"
"$out"
# Ordem aprovada no menu do cartao: Adiar logo acima de Tirar.
grep -q "OP_DETALHES, OP_ADIAR, OP_TIRAR_CONTINUAR" src/ctxmenu.c || { echo "cwadiado: ordem do menu"; exit 1; }
