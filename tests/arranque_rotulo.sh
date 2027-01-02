#!/bin/bash
# Relato de queda do webOS por /v1/registro/arranque (#1428): "arranque queda"
# so para quem morreu antes do primeiro quadro; queda com o app ja na tela sai
# como "queda". Usa a funcao de envio real, tirada de src/avisos.c.
#
#   bash tests/arranque_rotulo.sh
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arranque-rotulo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
awk '/RELATO DE FALHA DE ARRANQUE/{p=1} p && $0=="#endif"{exit} p' src/avisos.c > "$dir/arranque_envio_extraido.inc"
grep -q 'avisos_enviar_arranque' "$dir/arranque_envio_extraido.inc"
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} tests/arranque_rotulo.c -Isrc -I"$dir" -I/opt/homebrew/include -o "$dir/teste" -O1 -g \
  -Wall -Wno-format-truncation -Wno-unused-function
"$dir/teste"
