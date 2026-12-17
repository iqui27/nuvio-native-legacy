#!/usr/bin/env bash
# PR #1102 R2: saída por toque do PIN e do editor de perfis (render real, GLES2 sob xvfb).
#   bash tests/fluxo07_r2_toque.sh [pasta-de-saida]
set -euo pipefail
cd "$(dirname "$0")/.."
saida=${1:-$(mktemp -d "${TMPDIR:-/tmp}/fluxo07-r2-toque.XXXXXX")}
mkdir -p "$saida"
log=$(mktemp "${TMPDIR:-/tmp}/fluxo07-r2-toque-log.XXXXXX")
trap 'rm -f "$log"' EXIT
FAROL_SHOT_FONTE=tests/fluxo07_r2_toque.c FAROL_SHOT_DEFS="-DNV_SHOT_HOOKS -DNV_TOUCH_UI" bash tests/farol_shot.sh "$saida" | tee "$log"
grep -q '^fluxo07_r2_toque: ok$' "$log"
