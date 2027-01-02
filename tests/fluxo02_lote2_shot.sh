#!/bin/bash
# Captura no roteador e valida ordem, locale, foco e dimensões contra o pacote.
set -euo pipefail
cd "$(dirname "$0")/.."
lote="${FLUXO02_LOTE2_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-2-rolagem-unica}"
saida="${1:-${FLUXO02_LOTE2_PROVAS:-$lote/provas/$(git rev-parse HEAD)}/app}"
log="$(mktemp "${TMPDIR:-/tmp}/wt-fluxo02-lote2-captura.XXXXXX")"
trap 'rm -f "$log"' EXIT
bash tests/fluxo02_lote2.sh "$saida" | tee "$log"
python3 tests/fluxo02_lote2_pairs.py "$lote" "$saida" "$log"
