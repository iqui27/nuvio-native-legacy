#!/usr/bin/env bash
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../disponivel/preparar.sh" "$1"
cd "$1"
cp "$base"/{SondaPronta.kt,serie_drenagem.py,analise_drenagem.py,cancelar.sh,cancelar.py,pares.py} .
python3 -B "$base/instrumentar.py"
