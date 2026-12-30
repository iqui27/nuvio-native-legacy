#!/usr/bin/env bash
# O patch se aplica somente sobre a cópia em M do leitor extraído para a JVM.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../preparar.sh" "$1"
cd "$1"
tmp=$(mktemp -d "$PWD/extrair.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
bash "$base/../../preparar.sh" "$tmp/ref" 4f737ec9a74197a178f1b1076f8df4bcbc939756
mv "$tmp/ref"/{controle,PromocaoTest.kt} .
cp -R B M
(
    cd M
    test "$(shasum -a 256 OrigemPlayer.kt | cut -d' ' -f1)" = f10a6caff9b4ddd8acdaba9e39b56163d1dc04fb8a6fec9681ac7860fb957f7c
    patch -s -F 0 -p0 < "$base/prefixo.patch"
)
# A, B e M usam as mesmas medições e o mesmo extrator.
python3 -B "$base/instrumentar.py"
cp "$base"/{executar.sh,serie.py,analise.py,PrefixoTest.kt} .
