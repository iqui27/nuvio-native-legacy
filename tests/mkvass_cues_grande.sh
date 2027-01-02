#!/bin/bash
# 17/11: Cues de ~9 MB (remux com 137 legendas indexadas) lido em pedacos. Ver tests/mkvass_cues_grande.c.
#   bash tests/mkvass_cues_grande.sh                 # Mac (64 bits)
#   MKVASS_GRANDE_ARM=1 bash tests/mkvass_cues_grande.sh   # tambem no ARMv7 de 32 bits (nuvio-tpk-sdk)
set -eu
cd "$(dirname "$0")/.." && source tools/ctr.sh
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mkvass-cues-grande.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
FONTES="tests/mkvass_cues_grande.c src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/legenda.c src/asssinais.c tests/mkvass_i18n.c src/assrender.c src/dados.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c"
cc -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g -Wall -Wextra -Wno-deprecated-declarations $FONTES -o "$DIR/test" -lz -lm
mkdir "$DIR/dados"
(cd "$DIR" && NUVIO_DADOS="$DIR/dados" ./test)
if [ "${MKVASS_GRANDE_ARM:-0}" = 1 ]; then
  source tools/tpk/sdk.sh
  tpk_sdk
  ctr_run --rm --platform "$TPK_PLATFORM" -v "$PWD:/src:ro" -w /src "$TPK_IMAGE" sh -c \
    "gcc -Isrc -O1 -Wall -Wextra -Wno-deprecated-declarations $FONTES -o /tmp/t -lz -pthread -lm && \
     mkdir -p /tmp/d && cd /tmp && NUVIO_DADOS=/tmp/d ${TPK_EXEC[*]} ./t"
fi
