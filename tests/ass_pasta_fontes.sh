#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# So arquivo com assinatura de fonte vai ao libass (a .bin do firmware da C9
# nao). Ver tests/ass_pasta_fontes.c. A funcao testada nao depende do libass.
set -eu
cd "$(dirname "$0")/.."
cc -Isrc tests/ass_pasta_fontes.c src/assrender.c src/asssinais.c src/assperf.c src/asspeso.c src/assfios.c -o ${TMPDIR:-/tmp}/nuvio-ass-pasta-fontes-test -Wall
${TMPDIR:-/tmp}/nuvio-ass-pasta-fontes-test
