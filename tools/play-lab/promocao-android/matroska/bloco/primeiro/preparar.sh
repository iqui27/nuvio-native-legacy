#!/usr/bin/env bash
# Só gera os fontes para a JVM em novo diretório privado.
set -euo pipefail
umask 077
[[ $# == 1 || $# == 2 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO [RAIZ_GIT]" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
raiz=$(git -C "${2:-$base}" rev-parse --show-toplevel)
bash "$raiz/tools/play-lab/promocao-android/matroska/bloco/partes/preparar.sh" "$1" "$raiz"
cd "$1"
cp "$base"/{Primeiro.kt,Cpu.kt,serie_l.py,resumo_l.py} .
python3 -B -S "$base/ajustar.py"
