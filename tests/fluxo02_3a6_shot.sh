#!/bin/bash
# Captura no roteador dos Lotes 3-6 e valida ordem, locale, foco, motion e
# dimensões contra os três pacotes de spec.
set -euo pipefail
cd "$(dirname "$0")/.."
lotes=(
  "${FLUXO02_LOTE3_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-3-orbita-episodios}"
  "${FLUXO02_LOTE4_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-4-comunidade-spoiler}"
  "${FLUXO02_LOTE5_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-5-estilos-pagina}"
)
saida="${1:-${FLUXO02_3A6_PROVAS:-/tmp/fluxo02-3a6-provas}/app}"
log="$(mktemp "${TMPDIR:-/tmp}/wt-fluxo02-3a6-captura.XXXXXX")"
trap 'rm -f "$log"' EXIT
bash tests/fluxo02_3a6.sh "$saida" | tee "$log"
python3 tests/fluxo02_3a6_pairs.py "${lotes[@]}" "$saida" "$log"
