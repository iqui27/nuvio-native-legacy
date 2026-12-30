#!/usr/bin/env bash
# Reutiliza as classes A, B e M já compiladas. Não sobrescreve o extrator anterior.
set -euo pipefail
umask 077
[[ $# == 2 ]] || { echo "Uso: bash $0 BANCADA_PREFIXO ARQUIVO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
destino=$(cd "$(dirname "$2")" && pwd -P)/$(basename "$2")
cd "$1"
test -f jvm/compilado && test -s trechos.bin || exit 1
source dependencias.sh
tmp=$(mktemp -d "$PWD/pedido.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
nice -n 12 python3 -B "$base/perfil.py" "$tmp"
nice -n 12 javac -J-XX:ActiveProcessorCount=1 -proc:none -nowarn --release 17 \
    -cp "$basecp" -d "$tmp" "$tmp/Extracao.java"
export CLASSPATH_LAB="jvm/framework:$tmp:$basecp"
PYTHONPATH="$PWD" nice -n 12 python3 -B "$base/controle.py" "$destino"
python3 -B "$base/conferir.py" "$destino"
