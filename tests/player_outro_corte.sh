#!/bin/bash
# "So resta outro corte" na ilha, com o player de verdade. BMPs em <dir>.
#   bash tests/player_outro_corte.sh [dir]
set -eu
cd "$(dirname "$0")/.."
d=$(mktemp -d "${TMPDIR:-/tmp}/nv-outro-corte.XXXXXX")
trap 'rm -rf "$d"' EXIT
NV_OBJ="${NV_OBJ:-$d/obj}" NUVIO_SHOT_JOBS="${NUVIO_SHOT_JOBS:-4}" bash tests/player_osd_novo_shot.sh "${1:-$d/png}" --outro-corte
