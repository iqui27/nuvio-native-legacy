#!/usr/bin/env bash
# Exercita o bloco de desenho real sem depender de GPU, SDL ou firmware.
set -euo pipefail
cd "$(dirname "$0")/.."
umask 077
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-furo.XXXXXXXX")
trap 'rm -rf "$dir"' EXIT
# O mesmo teste pode rodar com src/player.c da base anterior à correção.
sed -n '/^#define NV_PLR_TPK_FURO_PRAZO_MS /,/^#endif/{ /^#endif/!p; }' src/player.c > "$dir/furo.inc"
test "$(grep -c '^#define NV_PLR_TPK_FURO_PRAZO_MS ' "$dir/furo.inc")" = 1
flags=(-std=c11 -Wall -Wextra -Werror -O1 -g -DNV_TPK)
if [[ "${SANITIZE:-0}" == 1 ]]; then
    flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
for alvo in comum tpk40; do
    if [[ "$alvo" == tpk40 ]]; then flags+=(-DNV_TPK40); fi
    "${CC:-cc}" "${flags[@]}" -I"$dir" tests/tpk_furo.c -o "$dir/teste"
    "$dir/teste"
done
