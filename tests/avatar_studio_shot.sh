#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-avatar-studio}"
mkdir -p "$saida"
FAROL_SHOT_DEFS="-DNV_TOUCH_UI -DNV_AVATAR_STUDIO_SHOT" FAROL_SHOT_FONTE=tests/avatar_studio_shot.c \
  bash tests/farol_shot.sh "$saida"
for prova in 01-rosto 02-cabelo 03-oculos 04-brincos 05-reacao 06-descartar \
    07-reduzido-inicio 08-reduzido-fim 09-reduzido-manual 10-yuna 11-armacao 12-joia \
    retrato-1080 retrato-1500 retrato-2400; do
  test -s "$saida/$prova.png"
done
