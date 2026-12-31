#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/playinicio.c -o "$d/test"
"$d/test" > "$d/log"
grep -q 'id=1 tentativa=2 evento=quadro ms=400 carga_ms=100' "$d/log"
test "$(grep -c 'evento=estavel ' "$d/log")" -eq 1
n() { grep -c "id=$1 .*evento=$2 " "$d/log" || true; }
test "$(n 4 erro_desfeito)" -eq 2
test "$(n 4 fundo)" -eq 1
test "$(n 4 sala)" -eq 1
test "$(n 4 folha)" -eq 1
test "$(n 4 troca_internet)" -eq 1
test "$(n 4 saida_voltar)" -eq 1
test "$(n 4 saida_externo)" -eq 0
test "$(n 4 fim_curto)" -eq 1
test "$(n 4 fim_erro)" -eq 0
test "$(n 4 esperas_ativas)" -eq 1
test "$(n 5 saida_outra)" -eq 1   # nada vaza do pedido anterior
grep -B1 'id=4 .*evento=fim_curto ' "$d/log" | grep -q 'evento=saida_voltar '
echo "playinicio: OK"
