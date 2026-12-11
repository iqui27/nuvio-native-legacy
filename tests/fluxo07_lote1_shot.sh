#!/bin/bash
# Gera as 70 capturas 1080p (35 Glass + 35 Solid) do Fluxo 07 Lote 1
# usando tests/farol_shot.sh (GLES2 FBO + xvfb-run -a, nunca display fixo).
set -euo pipefail
cd "$(dirname "$0")/.."

SAIDA="${1:-/home/ubuntu/nuvio-capturas-privado/fluxo07-lote1}"
mkdir -p "$SAIDA/glass" "$SAIDA/solid"
SAIDA="$(cd "$SAIDA" && pwd)"

DEFS='-DNV_SHOT_HOOKS -DNV_PERFIL_TEST -DNV_DIARIOUI_TEST -DNV_TESTE -DNV_SOCIALVIS_DEMO -DNV_REC_URL="https://nvteste.invalid"'
FAROL_SHOT_FONTE=tests/fluxo07_lote1_shot.c FAROL_SHOT_DEFS="$DEFS"   bash tests/farol_shot.sh "$SAIDA"

(
  cd "$SAIDA"
  sha256sum glass/*.png solid/*.png > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt
)
echo "fluxo07_lote1_shot.sh: ok ($SAIDA)"
