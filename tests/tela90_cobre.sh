#!/bin/bash
# As camadas que cobrem a tela inteira cobrem mesmo, com a interface em 100% e em 90%.
# Precisa de GL; escreve so em NUVIO_DADOS, uma pasta temporaria.
#   bash tests/tela90_cobre.sh        TELA90_PNG=/tmp/pasta guarda as telas
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tela90-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
bash tests/j4_compile.sh tests/tela90_cobre.c "$tmp/teste"
if [ -n "${TELA90_PNG:-}" ]; then mkdir -p "$TELA90_PNG"; fi
r=0
for e in 1 0.9; do
  mkdir -p "$tmp/dados-$e"
  NUVIO_ESCALA_TELA=$e NUVIO_DADOS="$tmp/dados-$e" "$tmp/teste" | grep -vE "^\[" || r=1
done
exit $r
