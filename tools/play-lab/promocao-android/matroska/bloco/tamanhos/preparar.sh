#!/usr/bin/env bash
# Somente a bancada. Usa o cronômetro de prioridade e extrai novamente o leitor sem P.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../prioridade/preparar.sh" "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
rev=8bd42225dbc4e53d01d1d0a74184fb55a8c34c50
test "$(cat revisao.txt)" = "$rev"
bash "$base/../../../preparar.sh" "$tmp/player" "$rev"
mv "$tmp/player/common/ParaleloDataSource.kt" R/
rm -- cruzar.py
cp "$base"/{Janelas.kt,serie.py,analise.py,janelas.py,perfis.py,executar.sh} .
python3 -B "$base/instrumentar.py"
