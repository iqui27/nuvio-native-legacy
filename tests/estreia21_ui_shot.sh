#!/usr/bin/env bash
# Capturas isoladas da biblioteca visual da Estreia 2.1, sem controlador.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-estreia21-ui-shot}"
mkdir -p "$saida"
FAROL_SHOT_FONTE=tests/estreia21_ui_shot.c FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  bash tests/farol_shot.sh "$saida"
