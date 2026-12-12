#!/bin/bash
# Recorte da entrada normal: convidado existe no codigo, mas nao pode ser
# exposto pela UI ate a decisao de isolamento/migracao. Os dois testes filhos
# usam codigos, paginas e falhas ficticios.
#   bash tests/fluxo00_entrada_normal.sh
set -eu
cd "$(dirname "$0")/.."
if grep -n 'login_convidado_habilitar(1)' src/app.c; then
  echo "fluxo00_entrada_normal: convidado voltou a ser exposto" >&2
  exit 1
fi
bash tests/fluxo00_lote1.sh
bash tests/parear.sh
printf 'fluxo00_entrada_normal: ok\n'
