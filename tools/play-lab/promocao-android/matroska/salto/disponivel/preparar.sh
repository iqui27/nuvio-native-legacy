#!/usr/bin/env bash
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../preparar.sh" "$1"
cd "$1"
cp "$base"/{SondaPronta.kt,serie_criterio.py,analise_criterio.py} .
python3 -B "$base/instrumentar.py"
