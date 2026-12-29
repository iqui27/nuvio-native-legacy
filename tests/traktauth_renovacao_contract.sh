#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# A reassinatura so pode nascer do grant refresh_token. Device flow e sync de
# conta nao provam continuidade do vinculo.
rg -q 'snprintf\(accessFio, sizeof accessFio, "%s", token\)' src/traktauth.c
# Os dois caminhos de renovação convergem em uma única gravação durável.
[ "$(rg -c 'enfileirarMigracaoRenovacao\(perfilFio, accessFio, t\)' src/traktauth.c)" = 1 ]
inicio=$(rg -n '^static void \*fioRenovar' src/traktauth.c | cut -d: -f1)
renovacao=$(sed -n "$inicio,/^}/p" src/traktauth.c)
printf '%s\n' "$renovacao" | rg -q 'int provaDuravel = enfileirarMigracaoRenovacao\(perfilFio, accessFio, t\)'
printf '%s\n' "$renovacao" | rg -q 'if \(!provaDuravel\)'
rg -q 'ilhasalvar_remoto_reassinar_hashes\(' src/traktauth.c
rg -q 'gerFio < geracaoLogout' src/traktauth.c
rg -q 'trakt_sessao_e_morta' src/ilhasalvar.c
rg -q 'contaRemotoPresente' src/ilhasalvar.c
if rg -n 'reassinar_(renovacao|hashes)' src/sync.c src/trakt.c; then
  echo 'traktauth renovacao: caminho incerto reassina fila' >&2
  exit 1
fi

if rg -q 'if \(!tokenNovo\) aplicarMigracoesRenovacao' src/traktauth.c; then
  echo 'traktauth renovacao: checagem fora da trava reabre a corrida de reassinatura' >&2
  exit 1
fi

# A decisao de adiar a migracao do perfil ativo tem de acontecer sob a mesma
# trava em que o fio enfileira a migracao e marca tokenNovo.
inicio=$(rg -n '^static void aplicarMigracoesRenovacao' src/traktauth.c | cut -d: -f1)
fim=$(rg -n '^// The worker records' src/traktauth.c | cut -d: -f1)
bloco=$(sed -n "${inicio},${fim}p" src/traktauth.c)
printf '%s
' "$bloco" | rg -q 'pthread_mutex_lock\(&trava\)'
printf '%s
' "$bloco" | rg -q 'tokenNovoLer\(\) && migracoes\[i\]\.perfil == perfil'
linha_lock=$(printf '%s
' "$bloco" | rg -n 'pthread_mutex_lock\(&trava\)' | head -1 | cut -d: -f1)
linha_guarda=$(printf '%s
' "$bloco" | rg -n 'tokenNovoLer\(\) && migracoes\[i\]\.perfil == perfil' | head -1 | cut -d: -f1)
if [ -z "$linha_lock" ] || [ -z "$linha_guarda" ] || [ "$linha_lock" -ge "$linha_guarda" ]; then
  echo 'traktauth renovacao: guarda de reassinatura fora da trava' >&2
  exit 1
fi

# Na ativacao, baixar tokenNovo, reassinar e so entao trocar a credencial no
# mesmo passo do laco principal. Nada fora dessa sequencia pode ver a fila com
# assinatura nova enquanto trakt.c ainda tem a credencial antiga.
linha_baixa=$(rg -n '^    tokenNovoEscrever\(0\);' src/traktauth.c | tail -1 | cut -d: -f1)
linha_aplica=$(rg -n '^    aplicarMigracoesRenovacao\(token\);' src/traktauth.c | tail -1 | cut -d: -f1)
linha_ativa=$(rg -n 'trakt_definir_restauracao\(token, nuvem_trakt_cliente\(\), perfil, notaVinculo\)' src/traktauth.c | tail -1 | cut -d: -f1)
if [ -z "$linha_baixa" ] || [ -z "$linha_aplica" ] || [ -z "$linha_ativa" ] ||
   [ "$linha_baixa" -ge "$linha_aplica" ] || [ "$linha_aplica" -ge "$linha_ativa" ]; then
  echo 'traktauth renovacao: reassinatura fora da ordem de ativacao' >&2
  exit 1
fi

# A renovacao prova continuidade apenas para o access token que ela mesma
# trouxe. Uma autorizacao nova por device flow nao pode herdar a reassinatura.
rg -q 'migracaoSha256\(ativacaoNova, ativacaoHash\)' src/traktauth.c
rg -q '!strcmp\(migracoes\[i\]\.nova, ativacaoHash\)' src/traktauth.c
rg -q 'ativacao nao e a renovacao que provou continuidade' src/traktauth.c

# O device flow (fioPoll) nao pode marcar migracao: uma autorizacao nova pode ser outra conta.
inicio=$(rg -n '^static void \*fioPoll' src/traktauth.c | cut -d: -f1)
fim=$(rg -n '^// Manda o token para a CONTA' src/traktauth.c | cut -d: -f1)
if sed -n "${inicio},${fim}p" src/traktauth.c | rg -q 'enfileirarMigracaoRenovacao'; then
  echo 'traktauth renovacao: device flow nao pode reassinar fila' >&2
  exit 1
fi

echo 'traktauth renovacao contract: PASS'
