#!/usr/bin/env bash
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 CSV_NOVO" >&2; exit 2; }
cd "$(dirname "$0")"
test -e jvm/compilado
source dependencias.sh
export CLASSPATH_LAB="jvm/framework:jvm/extrator:jvm/R:$basecp"
nice -n 12 python3 -S -B cancelar.py --medir "$1"
