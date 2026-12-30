#!/usr/bin/env bash
# Não compila. Prepara apenas o recorte de Play e os testes num diretório novo.
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO [RAIZ_GIT]" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
raiz=$(git -C "${2:-$base}" rev-parse --show-toplevel)
lab="$raiz/tools/play-lab/promocao-android"
rev=4dfdf63fb9905c58faaaee0507b4934dda975091
bash "$lab/matroska/bloco/tamanhos/preparar.sh" "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/recorte.XXXXXXXX")
trap 'rm -r -- "$tmp"' EXIT
bash "$lab/preparar.sh" "$tmp/ref" "$rev"
for f in "$tmp/ref/common/"*.kt; do
    if [[ "${f##*/}" == "ParaleloDataSource.kt" ]]; then
        [[ "$(shasum -a 256 "$f" | cut -d' ' -f1)" == "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094" ]]
    else
        cmp "$f" "R/${f##*/}"
    fi
done
printf '%s\n' "$rev" > revisao.txt
rm -- Janelas.kt janelas.py analise.py
cp "$base"/{Partes.kt,Defesas.kt,medicoes.py,execucao.py,resumo.py} .
python3 -S -B "$base/instrumentar.py"
