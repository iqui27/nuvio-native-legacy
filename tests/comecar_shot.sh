#!/bin/bash
# Capturas da tela "Começar" em PNG 1920x1080 pelo desenho C de produção, com
# as regras por evento de tecla do Lote 3 (Back no passo 1 fecha sem gravar,
# Back cancela a importação, segurar Back/OK não pula, foco geométrico sem
# volta e varredura D-pad de todos os passos). Janela GL escondida e FBO.
# O conjunto das 21 pranchas com manifesto fica em tests/fluxo00_lote3_shot.sh;
# este roda o mesmo harness sem exigir o pacote da spec.
#   bash tests/comecar_shot.sh /tmp/start
set -eu
cd "$(dirname "$0")/.."
saida="${1:-/tmp/nuvio-comecar}"
mkdir -p "$saida"
log="$saida/comecar_shot.log"
FAROL_SHOT_FONTE=tests/fluxo00_lote3_shot.c bash tests/farol_shot.sh "$saida" | tee "$log"
grep -q '^fluxo00_lote3_shot: ok$' "$log"
