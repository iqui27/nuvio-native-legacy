#!/bin/bash
# NV_COMPANION_VIDEO=1 acrescenta a gravação a 60 fps (precisa de ffmpeg).
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:?Informe um diretório novo de saída}
mkdir -p "$out/vidro" "$out/solido"
export FAROL_SHOT_FONTE=tests/companion_convite_shot.c
export FAROL_SHOT_DEFS='-DNV_SHOT_HOOKS -DNV_PERFIL_TEST -DNV_TESTE'
bash tests/farol_shot.sh "$out"
for m in vidro solido; do
  for f in convite depois consentimento permitir; do test -s "$out/$m/$f.png"; done
done
