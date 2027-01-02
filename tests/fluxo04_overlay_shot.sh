#!/usr/bin/env bash
# FLUXO 04 · FASE 4B — 42 capturas 1:1 do Sense Overlay (O1-O7) + O1-M1.
#
# ZERO REUSO: um PNG 1920x1080 por spec, o par 3840x1080 (Ref | App) por spec
# em lado/, pares.txt com o mapeamento exato dos 42, grade.png, motion.log
# (RESULTADO_MOTION: PASS — FAIL=0) e SHA256SUMS.txt verificavel.
#
#   bash tests/fluxo04_overlay_shot.sh [saida]
set -euo pipefail
cd "$(dirname "$0")/.."
repo=$PWD
pacotes=${FLUXO04_LOTES_DIR:-/home/ubuntu/nuvio-pencil-lotes}
postonly=0
if [ "${1:-}" = "--post-only" ]; then postonly=1; shift; fi
saida=${1:-$pacotes/swarm-provas/track4b-f04-overlay/$(git rev-parse HEAD)}
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)

if [ "$postonly" = 0 ]; then
  docker run --rm --network none --user "$(id -u):$(id -g)" \
    -v "$repo:/work" -v "$pacotes:/lotes:ro" -v "$saida:/provas" -w /work \
    -e LIBGL_ALWAYS_SOFTWARE=1 -e FAROL_SHOT_JOBS="${FAROL_SHOT_JOBS:-4}" \
    -e FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:--std=gnu11}" \
    -e FAROL_SHOT_DEFS='-DNV_SHOT_HOOKS -DNV_SOCIALVIS_DEMO' \
    -e FAROL_SHOT_FONTE=tests/fluxo04_overlay_shot.c \
    nuvio-build:2.1 bash tests/farol_shot.sh /provas
fi

docker run --rm -i --network none --user "$(id -u):$(id -g)" \
  -v "$repo:/work:ro" -v "$pacotes:/lotes:ro" -v "$saida:/provas" \
  -e PROVAS=/provas -e LOTES=/lotes \
  nuvio-build:2.1 python3 /work/tests/fluxo04_overlay_post.py /provas /lotes
