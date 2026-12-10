#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# A reassinatura so pode nascer do grant refresh_token. Device flow e sync de
# conta nao provam continuidade do vinculo.
rg -q 'snprintf\(accessFio, sizeof accessFio, "%s", token\)' src/traktauth.c
[ "$(rg -c 'enfileirarMigracaoRenovacao\(perfilFio, accessFio, t\)' src/traktauth.c)" = 2 ]
rg -q 'ilhasalvar_remoto_reassinar_renovacao\(' src/traktauth.c
rg -q 'gerFio < geracaoLogout' src/traktauth.c
rg -q 'trakt_sessao_e_morta' src/ilhasalvar.c
rg -q 'contaRemotoPresente' src/ilhasalvar.c
if rg -n 'reassinar_renovacao' src/sync.c src/trakt.c; then
  echo 'traktauth renovacao: caminho incerto reassina fila' >&2
  exit 1
fi

rg -q 'if \(!tokenNovo\) aplicarMigracoesRenovacao\(\);' src/traktauth.c
linha_aplica=$(rg -n '^    aplicarMigracoesRenovacao\(\);' src/traktauth.c | cut -d: -f1)
linha_ativa=$(rg -n 'trakt_definir\(token, nuvem_trakt_cliente\(\)\)' src/traktauth.c | tail -1 | cut -d: -f1)
[ -n "$linha_aplica" ] && [ -n "$linha_ativa" ] && [ "$linha_aplica" -lt "$linha_ativa" ]

# O device flow (fioPoll) nao pode marcar migracao: uma autorizacao nova pode ser outra conta.
inicio=$(rg -n '^static void \*fioPoll' src/traktauth.c | cut -d: -f1)
fim=$(rg -n '^// Manda o token para a CONTA' src/traktauth.c | cut -d: -f1)
if sed -n "${inicio},${fim}p" src/traktauth.c | rg -q 'enfileirarMigracaoRenovacao'; then
  echo 'traktauth renovacao: device flow nao pode reassinar fila' >&2
  exit 1
fi

echo 'traktauth renovacao contract: PASS'
