#!/bin/bash
# Pedido de canal durante a escolha da fonte. Ver tests/livetv_pedido_espera.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pedido-espera.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
s = Path('src/app.c').read_text()
start = s.index('  // CH+/- COM CANAL NO AR')
end = s.index('  // NUMERO DIGITADO (M7)', start)
ar = s.index('static void canalNoAr(void) {')
g = s.index('// CANAL GUARDADO (lembrete')
Path(sys.argv[1], 'guardado.h').write_text(s[g:s.index('static void spotAbrirPedido(', g)])
Path(sys.argv[1], 'pedidos.h').write_text(s[ar:s.index('\n}\n', ar) + 3] + 'static void pedidos(Uint32 agora) {\n' +
  s[start:s.index('  // A LISTA SOBRE O VIDEO', start)] + s[s.index('  // ULTIMO CANAL: "0"', start):end] + '}\n')
PY
cc -std=gnu11 -Wall -Wno-deprecated-declarations -I"$work" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/livetv_pedido_espera.c -o "$work/teste"
"$work/teste"
