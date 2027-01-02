#!/bin/bash
# Contraste do texto dos Ajustes no Solido e no Vidro. Ver tests/ajustes_contraste.py.
set -eu
cd "$(dirname "$0")/.."
python3 tests/ajustes_contraste.py
