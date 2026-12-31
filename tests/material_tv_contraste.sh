#!/bin/bash
# Contraste dos materiais de TV e alfa sobre o furo do video. Janela GL.
#   bash tests/material_tv_contraste.sh
set -eu
cd "$(dirname "$0")/.."
FAROL_SHOT_FONTE=tests/material_tv_contraste.c exec bash tests/farol_shot.sh
