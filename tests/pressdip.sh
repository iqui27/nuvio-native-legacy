#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Press-dip do OK: o card afunda enquanto a tecla esta apertada. Ver tests/pressdip.c.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra -O2 tests/pressdip.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-pressdip-test -lm
${TMPDIR:-/tmp}/nuvio-pressdip-test
rm -f ${TMPDIR:-/tmp}/nuvio-pressdip-test
grep -q 'pressdip_passo' src/home.c || { echo "FALHA: home.c nao usa pressdip_passo"; exit 1; }
# Palco: palcoGeo sobrescreve esc, entao o okDip nao mora em esc: o cartao inteiro
# (arte, placa e texto) afunda pela transformacao de cartaoEncolhe.
grep -q 'c == foco.coluna ? s \* okDip : s' src/home.c && grep -q 'gfx_item_ini([^;]*encolhe)' src/home.c || { echo "FALHA: Palco descarta okDip"; exit 1; }
