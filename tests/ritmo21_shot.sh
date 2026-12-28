#!/usr/bin/env bash
# Capítulos, prévias e acessibilidade em dados temporários.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-ritmo21-shot}"
mkdir -p "$saida"
FAROL_SHOT_FONTE=tests/ritmo21_shot.c FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  NUVIO_GUIA_AUDIO=0 bash tests/farol_shot.sh "$saida"
