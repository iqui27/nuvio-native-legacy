#!/bin/bash
# Guia com 25.558 canais: a janela copiada e igual a passada completa. Sem GL e sem rede.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guia-grande-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
bash tests/j4_compile.sh tests/guia_lista_grande.c "$tmp/teste"
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/teste" | grep -vE '^\['
