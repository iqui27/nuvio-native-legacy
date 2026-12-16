#!/bin/bash
# Capturas e regras da tela Conquistas (2.1) em PNG 1920x1080: hub, aba, familias,
# detalhe, aviso depois dos creditos e a porta Jornadas do Perfil. Antes, as
# regras por evento de tecla (layout, varredura D-pad, Voltar, aviso sem tomar o
# foco, Perfil). Janela GL ESCONDIDA e desenho num FBO. Fica fora da suite
# (*_shot.sh): precisa de GL.
#
#   bash tests/conquistas_shot.sh tests/out/conquistas/conquistas
set -eu
cd "$(dirname "$0")/.."
out="${1:-/tmp/nuvio-conquistas}"
export NV_CAPTURA=1
if [[ $(uname -s) == Linux ]]; then
  # O runner GLES2 cria seu proprio NUVIO_DADOS descartavel.
  export FAROL_SHOT_FONTE=tests/conquistas_shot.c
  exec env -u HOME bash tests/farol_shot.sh "$out"
fi
NUVIO_DADOS=$(mktemp -d /tmp/nuvio-conquistas-shot.XXXXXX)
export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT
BIN="${NUVIO_SHOT_BIN:-$NUVIO_DADOS/conquistas-shot}"
bash tests/j4_compile.sh tests/conquistas_shot.c "$BIN"
mkdir -p "$(dirname "$out")"
env -u HOME "$BIN" "$out"
