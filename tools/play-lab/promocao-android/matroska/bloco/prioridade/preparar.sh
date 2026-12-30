#!/usr/bin/env bash
# Extrai somente a revisão do leitor de reprodução, a mídia geradora e a bancada.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
rev=8bd42225dbc4e53d01d1d0a74184fb55a8c34c50
bash "$base/../../../preparar.sh" "$tmp/player" "$rev"
mv "$tmp/player/common" R
mv "$tmp/player"/{dependencias,stubs}.sh .
test "$(shasum -a256 R/OrigemPlayer.kt | cut -d' ' -f1)" = de80099f761eea2568ca59d951ae84d31cab08865564297efef2da31f95a9239
bash "$base/../../remux/preparar.sh" "$tmp/midia"
mv "$tmp/midia"/{gerar.sh,fixture.py,server.py,verify.py,remux.py} .
cp "$base"/../{ExtracaoBloco.java,MedirBloco.kt,ServidorBloco.kt,executar.sh,referencia.py} .
cp "$base"/{serie.py,analise.py,cruzar.py} .
printf '%s\n' "$rev" > revisao.txt
python3 -B "$base/instrumentar.py"
