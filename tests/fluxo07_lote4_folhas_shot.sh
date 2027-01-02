#!/bin/bash
# G-14 a G-16. Cada execução do binário recebe o diretório de um material.
set -euo pipefail
cd "$(dirname "$0")/.."
saida=${1:?Informe o diretório de saída}
mkdir -p "$saida/vidro" "$saida/solido"
saida=$(cd "$saida" && pwd)
export FAROL_SHOT_FONTE=tests/fluxo07_lote4_folhas_shot.c
export FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS
for material in vidro solido; do
  unset NV_F07_SOLIDO
  if [[ $material = solido ]]; then export NV_F07_SOLIDO=1; fi
  destino="$saida/$material"
  bash tests/farol_shot.sh "$destino" | tee "$destino/folhas.log"
  test "$(grep -c "^G-.* material=$material .* UI=100% .* Texto=100%" "$destino/folhas.log")" = 3
  test -s "$destino/ajustes-folhas.txt"
  for cena in 14-V2zeM 15-qr8MN 16-wjnri; do
    test -s "$destino/after-g-$cena.png"
  done
done
