#!/bin/bash
# Anel em disco do timeshift. NUVIO_TS_DIR=/caminho/do/pendrive mede outro volume.
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
for solta in 0 1; do   # 1 = como no Android: nenhum arquivo aberto entre acessos
cc -Wall -Wextra -DTSD_SOLTA=$solta tests/timeshift_disco.c -lpthread -o ${TMPDIR:-/tmp}/nuvio-timeshift-disco
${TMPDIR:-/tmp}/nuvio-timeshift-disco "${NUVIO_TS_DIR:-${TMPDIR:-/tmp}/nuvio-timeshift-disco.$$}"
done
