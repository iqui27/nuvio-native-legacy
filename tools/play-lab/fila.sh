#!/bin/sh
# Compara a árvore de trabalho com uma revisão local. Exemplo de uso
# sh tools/play-lab/fila.sh f3a8bddb5
set -eu
cd "$(dirname "$0")/../.."
if [ "$#" -gt 1 ]; then echo "Uso: $0 [revisão-base]" >&2; exit 2; fi
base=$(git rev-parse --verify --end-of-options "${1:-HEAD}^{commit}")
work=$(mktemp -d "${TMPDIR:-/tmp}/play-lab-fila.XXXXXX")
trap 'rm -f "$work/base.c" "$work/base.o" "$work/fila"; rmdir "$work"' EXIT
git show "$base:src/fonteauto.c" > "$work/base.c"
# A base e a versão local usam o mesmo compilador, flags e cabeçalhos.
# Renomear só os símbolos públicos permite executar ambas no mesmo processo.
compilar() { "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Isrc "$@"; }
compilar -c "$work/base.c" -o "$work/base.o" \
  -Dfonteauto_fila_o=base_fila_o -Dfonteauto_fila_g=base_fila_g \
  -Dfonteauto_fila=base_fila -Dfonteauto_tentativas=base_tentativas \
  -Dfonteauto_primeira=base_primeira -Dfonteauto_pode_decidir=base_pode_decidir
compilar tools/play-lab/fila.c src/fonteauto.c "$work/base.o" -o "$work/fila"
"$work/fila" "$base" "$(git hash-object src/fonteauto.c)"
