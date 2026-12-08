#!/bin/bash
# Fluxo 02 Lotes 3-6, pelo mesmo binário headless usado para comportamento e PNGs.
set -euo pipefail
cd "$(dirname "$0")/.."
lote="${FLUXO02_LOTE2_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-2-rolagem-unica}"
export FLUXO02_LOTE2_ASSETS="${FLUXO02_LOTE2_ASSETS:-$lote/assets/componentes2.lib-assets-2}"
export FAROL_SHOT_FONTE=tests/fluxo02_3a6_shot.c FAROL_SHOT_DEFS='-DNV_SHOT_HOOKS -DNV_TOUCH_UI -DNV_MUSICA_SHOT'
export FAROL_SHOT_CFLAGS="${FAROL_SHOT_CFLAGS:+$FAROL_SHOT_CFLAGS }-std=gnu11"
export FAROL_SHOT_JOBS="${FAROL_SHOT_JOBS:-16}"
saida="${1:--}"
if [ "$saida" != - ]; then
  mkdir -p "$saida"
  saida="$(realpath "$saida")"
fi
log="$(mktemp "${TMPDIR:-/tmp}/wt-fluxo02-3a6-teste.XXXXXX")"
trap 'rm -f "$log"' EXIT
if [ "$(uname -s)" = Darwin ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2; then
  bash tests/farol_shot.sh "$saida" | tee "$log"
else
  mounts=(-v "$PWD":/work -v "$FLUXO02_LOTE2_ASSETS":/assets:ro)
  if [ "$saida" != - ]; then mounts+=(-v "$saida":/saida); saida=/saida; fi
  docker run --rm --network none --user "$(id -u):$(id -g)" "${mounts[@]}" -w /work \
    -e HOME=/tmp -e LIBGL_ALWAYS_SOFTWARE=1 -e FLUXO02_LOTE2_ASSETS=/assets \
    -e FAROL_SHOT_FONTE -e FAROL_SHOT_DEFS -e FAROL_SHOT_CFLAGS -e FAROL_SHOT_JOBS nuvio-build:2.1 \
    bash tests/farol_shot.sh "$saida" | tee "$log"
fi
grep -q '^fluxo02_3a6: ok$' "$log"
echo "fluxo02_3a6.sh: $(grep -c '^  ok:' "$log") verificações"
