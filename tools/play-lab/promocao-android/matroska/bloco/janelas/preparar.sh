#!/usr/bin/env bash
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../tamanhos/preparar.sh" "$1"
cd "$1"
# Somente a cópia temporária. O leitor volta ao valor real de 4 MiB.
rm -- Janelas.kt janelas.py perfis.py gerar_alta.sh remux_alta.py
cp "$base"/{Faixas.kt,serie.py,analise.py,executar.sh} .
python3 -B "$base/instrumentar.py"
