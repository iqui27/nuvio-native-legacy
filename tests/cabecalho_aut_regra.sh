#!/usr/bin/env bash
# Buffers de Authorization de recomenda_cabecalhos. Ver tests/cabecalho_aut_regra.py.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 -I tests/cabecalho_aut_regra.py
