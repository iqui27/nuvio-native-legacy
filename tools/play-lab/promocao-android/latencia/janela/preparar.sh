#!/usr/bin/env bash
# Monta duas cópias efêmeras da mesma revisão. Nada é aplicado na árvore Android.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$1"
destino=$(cd "$1" && pwd -P)
tmp=$(mktemp -d "$destino/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
bash "$base/../../preparar.sh" "$tmp/base" 4f737ec9a74197a178f1b1076f8df4bcbc939756
mv "$tmp/base/common" "$destino/B"
cp -R "$destino/B" "$destino/J"
mv "$tmp/base/controle" "$destino/controle"
cp "$tmp/base"/{PromocaoTest.kt,dependencias.sh,stubs.sh} "$destino/"
cp "$base/../Medir.kt" "$destino/"
cp "$base"/{executar.sh,rodar.py} "$destino/"
python3 -B "$base/laboratorio.py" "$destino"
printf 'Material pronto em %s\n' "$destino"
