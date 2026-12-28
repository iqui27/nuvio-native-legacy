#!/usr/bin/env bash
# Capturas B01–B03 e verificações de pausa, movimento e toque, em dados isolados.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-novidades21-shot}"
mkdir -p "$saida"
defs=-DNV_SHOT_HOOKS
if [[ -n "${N21_RETRATO:-}" ]]; then defs+=" -DNV_TOUCH_UI"; fi
FAROL_SHOT_FONTE=tests/novidades21_shot.c FAROL_SHOT_DEFS="$defs" \
  bash tests/farol_shot.sh "$saida"
