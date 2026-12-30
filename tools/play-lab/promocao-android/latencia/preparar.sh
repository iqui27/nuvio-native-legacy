#!/usr/bin/env bash
# Extrai só os leitores e seus auxiliares para uma pasta privada e nova.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$1"
destino=$(cd "$1" && pwd -P)
tmp=$(mktemp -d "$destino/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
bash "$base/../preparar.sh" "$tmp/A" 354509832bd1034c85ff4b89a9699a6d64a9541d
bash "$base/../preparar.sh" "$tmp/B" 4f737ec9a74197a178f1b1076f8df4bcbc939756
for versao in A B; do
    mv "$tmp/$versao/common" "$destino/$versao"
done
cp "$tmp/B"/{dependencias,stubs}.sh "$destino/"
cp "$base"/{Medir.kt,executar.sh,rodadas.py} "$destino/"
printf 'Material pronto em %s\n' "$destino"
