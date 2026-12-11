#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) != Darwin ]] &&
   ! pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 &&
   [[ -z ${NUVIO_SEM_DOCKER:-} ]]; then
  exec docker run --rm --network none -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 -e HOME=/tmp -e CC="${CC:-cc}" -e SANITIZE="${SANITIZE:-0}" \
    nuvio-build:2.1 bash tests/teclado_a4_fbo.sh "$@"
fi
log=$(mktemp "${TMPDIR:-/tmp}/teclado-a4-fbo.XXXXXX")
out_tmp=""
if [[ -n ${1:-} ]]; then
  out="$1"
  mkdir -p "$out"
else
  out_tmp=$(mktemp -d "${TMPDIR:-/tmp}/teclado-a4-out.XXXXXX")
  out="$out_tmp"
fi
trap 'rm -f "$log"; [[ -n "$out_tmp" ]] && rm -rf "$out_tmp"' EXIT
FAROL_SHOT_FONTE=tests/teclado_a4_fbo.c bash tests/farol_shot.sh "$out" | tee "$log"
rg -q '^teclado_a4_fbo: ok$' "$log" || grep -q '^teclado_a4_fbo: ok$' "$log"
