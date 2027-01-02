#!/bin/bash
# As saidas da pagina da colecao em src/app.c: "Abrir addons", "Abrir ajustes" e
# Trailer. Compila os trechos REAIS com dubles; sem janela, GL nem rede.
#
#   bash tests/colecao_saidas.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-colecao-saidas.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
app = Path('src/app.c').read_text()
def trecho(ini, fim):
    a = app.index(ini)
    return app[a:app.index(fim, a)] + '\n'
Path(sys.argv[1], 'tecla.inc').write_text(trecho('static Uint32 maoEm;', 'static int maoParada(').replace('static Uint32 pnOkEm;', 'static Uint32 pnOkEm __attribute__((unused));'))
Path(sys.argv[1], 'armar.inc').write_text(trecho('static int homeAcaoDet = -1;', 'static int cwRewatch'))
Path(sys.argv[1], 'sair.inc').write_text(trecho('static void colecaoSairPara(void) {', 'static void voltarTela('))
Path(sys.argv[1], 'espera.inc').write_text(trecho('  if (homeAcaoDet >= 0) {', '  if (menu_escolheu()) {'))
Path(sys.argv[1], 'pedidos.inc').write_text(trecho('  { int idx = vertudo_pediu_trailer();', '  srvsetup_atualizar(agora);'))
PY
"${CC:-cc}" -Wall -Wextra -Werror -Wno-unused-function -O1 -g ${SANITIZE:+-fsanitize=address,undefined} \
  -I"$work" tests/colecao_saidas.c -o "$work/teste"
"$work/teste"
