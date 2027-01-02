#!/usr/bin/env bash
# Cor, icone e frase de todo aviso da ilha. Ver tests/ilha_avisos_regra.py.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 -I tests/ilha_avisos_regra.py
