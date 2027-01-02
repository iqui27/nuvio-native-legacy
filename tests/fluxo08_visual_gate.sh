#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
python3 tests/fluxo08_visual_gate.py
