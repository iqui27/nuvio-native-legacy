#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-abastopo}"
mkdir -p "$saida"
NUVIO_SHOT_ABASTOPO=1 bash tests/vertudo_shot.sh "$saida/colecao"
