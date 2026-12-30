#!/usr/bin/env bash
# Extrai a mesma revisão R para os dois lados. Não executa mídia ou JVM.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
rev=8bd42225dbc4e53d01d1d0a74184fb55a8c34c50
bash "$base/../../preparar.sh" "$tmp/player" "$rev"
mv "$tmp/player/common" R
mv "$tmp/player"/{dependencias,stubs}.sh .
test "$(shasum -a256 R/OrigemPlayer.kt | cut -d' ' -f1)" = de80099f761eea2568ca59d951ae84d31cab08865564297efef2da31f95a9239
test "$(shasum -a256 R/HttpPreparo.kt | cut -d' ' -f1)" = a6bca47e8548b8e1a6e325a66bc6917483700c79e8c8395573f4ee3663692f8a
bash "$base/../remux/preparar.sh" "$tmp/midia"
mv "$tmp/midia"/{gerar.sh,fixture.py,server.py,verify.py,remux.py} .
cp "$base"/{ExtracaoSalto.java,MedirSalto.kt,ServidorSalto.kt,executar.sh,serie.py,analise.py} .
printf '%s\n' "$rev" > revisao.txt
