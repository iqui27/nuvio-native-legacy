#!/usr/bin/env bash
# Capturas da primitiva Aurora em GL escondido. Fica fora da suite comum por
# precisar de contexto GL/Xvfb, como os demais *_shot.sh.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-aurora}"
mkdir -p "$(dirname "$saida")"
FAROL_SHOT_FONTE=tests/gfx_aurora_shot.c bash tests/farol_shot.sh "$saida"
