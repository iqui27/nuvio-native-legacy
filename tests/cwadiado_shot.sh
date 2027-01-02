#!/bin/bash
# Capturas de "Adiar por 7 dias" (cwadiado_shot.c): o app inteiro no build de
# tests/farol_shot.sh, janela GL escondida. Linux (xvfb-run): usa --wrap. Fora da suite.
#   bash tests/cwadiado_shot.sh <pasta>
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-cwadiado-shots}"
mkdir -p "$saida"
TMPDIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwadiado.XXXXXX")
export TMPDIR
trap 'rm -rf "$TMPDIR"' EXIT
FAROL_SHOT_FONTE=tests/cwadiado_shot.c FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:--std=gnu11 -Wl,--wrap=SDL_GetTicks}" FAROL_SHOT_JOBS="${FAROL_SHOT_JOBS:-6}" \
  bash tests/farol_shot.sh "$saida"
