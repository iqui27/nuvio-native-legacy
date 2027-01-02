#!/bin/bash
# Fluxo 02 · Lote 1 (hero [spec] + More + overlays): comportamento. Ver o
# cabecalho de tests/fluxo02_lote1.c. Sem rede e sem conta; usa o build do app
# inteiro de tests/farol_shot.sh (sem SDL no host, no Docker nuvio-build:2.1).
#   bash tests/fluxo02_lote1.sh
set -eu -o pipefail
cd "$(dirname "$0")/.."
export FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:+$FAROL_SHOT_CFLAGS }-std=gnu11"
log="$(mktemp "${TMPDIR:-/tmp}/nuvio-fluxo02-lote1.XXXXXX")"
trap 'rm -f "$log"' EXIT
if [ "$(uname -s)" = Darwin ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null \
   || [ -n "${NUVIO_SEM_DOCKER:-}" ]; then
  FAROL_SHOT_FONTE=tests/fluxo02_lote1.c bash tests/farol_shot.sh 2>&1 | tee "$log"
else
  docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 \
    -e HOME=/tmp -e FAROL_SHOT_CFLAGS nuvio-build:2.1 \
    bash -c 'FAROL_SHOT_FONTE=tests/fluxo02_lote1.c bash tests/farol_shot.sh' 2>&1 | tee "$log"
fi
grep -q '^fluxo02_lote1: ok' "$log" || { echo "fluxo02_lote1.sh: FALHOU"; exit 1; }
echo "fluxo02_lote1.sh: ok ($(grep -c '^  ok:' "$log") conferencias)"
