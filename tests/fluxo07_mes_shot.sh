#!/bin/bash
# NV_F07_ARTE=/caminho/f01 bash tests/fluxo07_mes_shot.sh <saida>
set -euo pipefail
cd "$(dirname "$0")/.."
: "${NV_F07_ARTE:?Informe o diretório de cartazes f01}"
export FAROL_SHOT_FONTE=tests/fluxo07_mes_shot.c
export FAROL_SHOT_DEFS='-DNV_SHOT_HOOKS -DNV_PERFIL_TEST -DNV_DIARIOUI_TEST -DNV_SOCIALVIS_DEMO -DNV_TESTE -DNV_REC_URL="https://nvteste.invalid"'
bash tests/farol_shot.sh "${1:?Informe o diretório de saída}"
