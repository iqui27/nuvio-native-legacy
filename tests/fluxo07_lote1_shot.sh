#!/bin/bash
# Gera as 70 capturas 1080p (35 Glass + 35 Solid) do Fluxo 07 Lote 1
# usando tests/farol_shot.sh (GLES2 FBO + xvfb-run -a, nunca display fixo).
set -euo pipefail
cd "$(dirname "$0")/.."

SAIDA="${1:-/home/ubuntu/nuvio-capturas-privado/fluxo07-lote1}"
# O runner compartilhado pode sair sem capturar quando não há GL. Não
# reutilizar quadros de uma execução anterior, mesmo com a mesma saída.
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f07-lote1.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/glass" "$work/solid"

DEFS='-DNV_SHOT_HOOKS -DNV_PERFIL_TEST -DNV_DIARIOUI_TEST -DNV_TESTE -DNV_SOCIALVIS_DEMO -DNV_REC_URL="https://nvteste.invalid"'
if [[ $(uname -s) == Linux ]]; then
  export FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:-} -Wl,--wrap=SDL_GetTicks"
fi
FAROL_SHOT_FONTE=tests/fluxo07_lote1_shot.c FAROL_SHOT_DEFS="$DEFS" bash tests/farol_shot.sh "$work"

(
  cd "$work"
  sha256sum {glass,solid}/{H-{01..19},D-{01..16}}.png > SHA256SUMS.txt
)
mkdir -p "$SAIDA/glass" "$SAIDA/solid"
for material in glass solid; do
  cp "$work/$material"/*.png "$SAIDA/$material/"
done
cp "$work/SHA256SUMS.txt" "$SAIDA/"
(cd "$SAIDA" && sha256sum -c SHA256SUMS.txt)
echo "fluxo07_lote1_shot.sh: ok ($SAIDA)"
