#!/bin/bash
# Lobby entry contract and host + two guests through the production sync engine.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tests/juntos_fluxo_review.py
# Execute the current lobby, M7 chat and invitation contracts against production.
bash tests/f10_lote1_core.sh
bash tests/f10_player_contratos.sh
bash tests/f10_convites_fila.sh
node tests/juntos_fluxo.mjs
node --test servidor/juntos/teste-logica.mjs
bash tests/juntos_sim.sh

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-juntos-flow.XXXXXX")
trap 'rm -rf "$work"' EXIT
ccbin="${CC:-cc}"
flags=(-std=gnu11 -Isrc -Wno-deprecated-declarations)
source tests/f10_sdl.sh
if [ "$(uname -s)" != Darwin ]; then flags+=(-DNV_LINUX_DESKTOP); fi
"$ccbin" -fsyntax-only "${flags[@]}" "${sdl_cf[@]}" src/app.c
