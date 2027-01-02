#!/bin/bash
# NV_F07_ARTE=/caminho/f01 bash tests/fluxo07_lote4_hub_shot.sh <saida>
set -euo pipefail
cd "$(dirname "$0")/.."
: "${NV_F07_ARTE:?Informe o diretório de cartazes f01}"
saida=${1:?Informe o diretório de saída}
mkdir -p "$saida/vidro" "$saida/solido"
saida=$(cd "$saida" && pwd)
export FAROL_SHOT_FONTE=tests/fluxo07_lote4_hub_shot.c
export FAROL_SHOT_DEFS='-DNV_SHOT_HOOKS -DNV_PERFIL_TEST -DNV_SOCIALVIS_DEMO -DNV_TESTE -DNV_REC_URL="https://nvteste.invalid"'
for material in vidro solido; do
  unset NV_F07_SOLIDO
  if [[ $material = solido ]]; then export NV_F07_SOLIDO=1; fi
  destino="$saida/$material"
  bash tests/farol_shot.sh "$destino" | tee "$destino/hub.log"
  test "$(grep -c '^G-' "$destino/hub.log")" = 3
  grep -q "^G-17-i3TEGs locale=en foco=infantil:proximo material=$material .* UI=100% .* Texto=100% " "$destino/hub.log"
  grep -q "^G-18-Q48C6 locale=en foco=menu:trocar-perfil material=$material .* UI=100% .* Texto=100% " "$destino/hub.log"
  test -s "$destino/ajustes-hub.txt"
  test -s "$destino/after-g-17-i3TEGs.png"
  test -s "$destino/after-g-17-kids.png"
  test -s "$destino/after-g-18-Q48C6.png"
done
