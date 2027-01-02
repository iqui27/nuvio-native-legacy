#!/bin/bash
# Empacotamento IEC-61937 puro do core DTS (sem player/receiver).
set -eu
cd "$(dirname "$0")/.."
cc -std=c11 -O1 -g -Wall -Wextra -Werror -Isrc tests/dts_iec61937.c -o "${TMPDIR:-/tmp}/nuvio-iec61937-tests"
"${TMPDIR:-/tmp}/nuvio-iec61937-tests"
