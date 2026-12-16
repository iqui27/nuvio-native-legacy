#!/bin/bash
# G-01 a G-13 com as 36 capas de componentes2.lib-assets-2/f01 do handoff.
# NV_F07_ARTE=/caminho/f01 bash tests/fluxo07_lote4_shot.sh <saida>
set -euo pipefail
cd "$(dirname "$0")/.."
: "${NV_F07_ARTE:?Informe o diretório de cartazes f01}"
saida=${1:?Informe o diretório de saída}
mkdir -p "$saida/vidro" "$saida/solido"
saida=$(cd "$saida" && pwd)
export FAROL_SHOT_FONTE=tests/fluxo07_lote4_shot.c
export FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS
for material in vidro solido; do
  unset NV_F07_SOLIDO
  if [[ $material = solido ]]; then export NV_F07_SOLIDO=1; fi
  destino="$saida/$material"
  bash tests/farol_shot.sh "$destino" | tee "$destino/seletor.log"
  test "$(grep -c '^G-.* UI=100% .* Texto=100%' "$destino/seletor.log")" = 13
  test -s "$destino/ajustes-seletor.txt"
done
