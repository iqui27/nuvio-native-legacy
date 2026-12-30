#!/usr/bin/env bash
# Reutiliza a preparação dos testes e os auxiliares da primeira série.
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
cp -R "$destino/B" "$destino/K"
mv "$tmp/base/controle" "$destino/controle"
cp "$tmp/base"/{PromocaoTest.kt,dependencias.sh,stubs.sh} "$destino/"
cp "$base/../Medir.kt" "$destino/"
sed 's/for lado in B J/for lado in B K/g' "$base/../janela/executar.sh" > "$destino/executar.sh"
python3 -B "$base/laboratorio.py" "$destino"
printf 'Material pronto em %s\n' "$destino"
