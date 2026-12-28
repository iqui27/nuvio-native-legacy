#!/usr/bin/env bash
# Capturas D00.1–D00.6, retomada, troca de perfil e decisões no processo nativo.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-estreia21-shot}"
mkdir -p "$saida"
FAROL_SHOT_FONTE=tests/estreia21_shot.c FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  bash tests/farol_shot.sh "$saida"
