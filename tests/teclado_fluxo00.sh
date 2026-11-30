#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) != Darwin ]] &&
   ! pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 &&
   [[ -z ${NUVIO_SEM_DOCKER:-} ]]; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 -e HOME=/tmp nuvio-build:2.1 bash tests/teclado_fluxo00.sh
fi
log=$(mktemp "${TMPDIR:-/tmp}/teclado-fluxo00.XXXXXX")
trap 'rm -f "$log"' EXIT
FAROL_SHOT_FONTE=tests/teclado_fluxo00.c bash tests/farol_shot.sh | tee "$log"
rg -q '^teclado_fluxo00: ok$' "$log" || grep -q '^teclado_fluxo00: ok$' "$log"
