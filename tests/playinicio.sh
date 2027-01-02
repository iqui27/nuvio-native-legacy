#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/playinicio.c -o "$d/test"
"$d/test" > "$d/log"
grep -q 'id=1 tentativa=2 evento=quadro ms=400 carga_ms=100' "$d/log"
test "$(grep -c 'id=1 .*evento=estavel ' "$d/log")" -eq 1
# Aos 30 s de avanco exatos (ms desde o pedido), como antes do primeiro minuto.
grep -q 'id=7 tentativa=1 evento=estavel ms=30200 ' "$d/log"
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
test "$(n 6 trava)" -eq 2
test "$(n 6 destrava)" -eq 2
test "$(n 6 minuto)" -eq 1
test "$(n 7 erro_tardio)" -eq 1
test "$(n 7 carga_tardia)" -eq 1
test "$(n 7 trava)" -eq 1
test "$(n 7 erro)" -eq 0
test "$(n 8 trava)" -eq 3
test "$(n 8 destrava)" -eq 0
test "$(n 9 minuto)" -eq 0
test "$(n 10 erro_tardio)" -eq 1
test "$(n 10 trava)" -eq 1
test "$(n 10 minuto)" -eq 1
grep -B1 'id=4 .*evento=fim_curto ' "$d/log" | grep -q 'evento=saida_voltar '
echo "playinicio: OK"
