#!/bin/bash
# Arranque normal com modulos reais e transporte ficticio: a intencao aceita
# chega ao destino elegivel sem abrir o Diario. Uso: provboot.sh
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out="${TMPDIR:-/tmp}/nuvio-provboot-tests"
cc ${flags[@]+"${flags[@]}"} src/trakt.c src/traktauth.c src/simkl.c src/simklauth.c src/provnota.c src/diario.c src/diarionomes.c tests/stub_fichameta.c src/js.c src/jsw.c src/metaprov.c src/metaep.c \
  tests/provboot.c tests/prov_rede_stub.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -w -lpthread 2>/dev/null || {
  cc ${flags[@]+"${flags[@]}"} src/trakt.c src/traktauth.c src/simkl.c src/simklauth.c src/provnota.c src/diario.c src/diarionomes.c tests/stub_fichameta.c src/js.c src/jsw.c src/metaprov.c src/metaep.c \
    tests/provboot.c tests/prov_rede_stub.c tests/dados_ler_estado_stub.c \
    -Isrc -o "$out" -O1 -g -lpthread
}
seed() {
  RUN="${TMPDIR:-/tmp}/provboot-$1"
  rm -rf "$RUN"; mkdir -p "$RUN/dados"
  printf 'tok-simkl-ficticio\t00000000-0000-4000-8000-000000000002\n' > "$RUN/dados/simkl-p1.txt"
  printf 'tok-ficticio\tclient-ficticio\t\t0\t0\t0\t00000000-0000-4000-8000-000000000001\n' > "$RUN/dados/trakt-p1.txt"
  PROVBOOT_DIR="$RUN" PROVBOOT_TRAVAR=1 "$out" 1 2>/dev/null
  CAP="$RUN/dados/captura.txt"
}
sem_post() {
  if test -f "$CAP" && grep -q "$1" "$CAP"; then
    echo "FALHOU: POST inesperado ($1)"
    exit 1
  fi
}

# 1) mesma conta: os dois POSTs saem no arranque, sem abrir o Diario
seed t1
PROVBOOT_DIR="$RUN" "$out" 2 >/dev/null 2>/dev/null
CAP="$RUN/dados/captura.txt"
test -f "$CAP" || { echo "FALHOU: nenhum POST no arranque — perda permanente"; exit 1; }
grep -q 'api.trakt.tv/sync/ratings' "$CAP" || { echo "FALHOU: sem POST trakt no arranque"; exit 1; }
grep -q 'api.simkl.com/sync/ratings' "$CAP" || { echo "FALHOU: sem POST simkl no arranque"; exit 1; }
grep -q 'Bearer tok-ficticio' "$CAP" || { echo "FALHOU: trakt sem a conta"; exit 1; }
grep -q 'Bearer tok-simkl-ficticio' "$CAP" || { echo "FALHOU: simkl sem a conta"; exit 1; }
grep -q '"rating":8' "$CAP" || { echo "FALHOU: sem a ultima nota aceita"; exit 1; }
grep -q 'tt6601' "$CAP" || { echo "FALHOU: payload sem o titulo"; exit 1; }
cp "$CAP" "${TMPDIR:-/tmp}/provboot-captura.txt"
echo "cenario 1 (arranque normal, dois destinos, sem abrir o Diario): OK"

# 2) conta Trakt trocada por ativacao nova: trakt revogado; simkl sai
seed t2
PROVBOOT_DIR="$RUN" "$out" 3 >/dev/null 2>/dev/null
CAP="$RUN/dados/captura.txt"
if test -f "$CAP" && grep -q 'api.trakt.tv' "$CAP"; then
  echo "FALHOU: trakt reenviou para conta trocada — consentimento reaproveitado"; exit 1
fi
grep -q 'api.simkl.com/sync/ratings' "$CAP" || { echo "FALHOU: simkl da mesma conta devia sair"; exit 1; }
echo "cenario 2 (conta trakt trocada: revogado; simkl da mesma conta sai): OK"


# 3) journal corrompido antes do arranque: pareamento novo nao e refem —
# ativa para as demais funcoes; reenvio incerto isolado; arquivo intacto
seed t3
JOURNAL=$(ls "$RUN/dados"/diario-pend-u*-p1.txt 2>/dev/null | head -1)
test -f "$JOURNAL" || { echo "FALHOU: sem journal para corromper"; exit 1; }
printf '# nuvio diario v1 dono=xx\nlinha corrompida sem campos\n' > "$JOURNAL"
SUMANTES=$(sha256sum "$JOURNAL" | cut -d' ' -f1)
rm -f "$RUN/dados/captura.txt"
PROVBOOT_DIR="$RUN" "$out" 4 >/dev/null 2>/dev/null || { echo "FALHOU: pareamento recusado por journal ilegivel"; exit 1; }
CAP="$RUN/dados/captura.txt"
if test -f "$CAP" && grep -q 'sync/ratings' "$CAP"; then
  echo "FALHOU: reenvio incerto saiu com journal ilegivel"; exit 1
fi
SUMDEPOIS=$(sha256sum "$JOURNAL" | cut -d' ' -f1)
test "$SUMANTES" = "$SUMDEPOIS" || { echo "FALHOU: journal ilegivel foi regravado"; exit 1; }
ls "$RUN/dados"/diario-revog-u*-d0.txt >/dev/null 2>&1 || { echo "FALHOU: marca dagua duravel ausente"; exit 1; }
echo "cenario 3 (journal ilegivel: pareamento livre, reenvio isolado, arquivo intacto, marca duravel): OK"

# 4) substituir a credencial no disco sem revogar, antes de qualquer replay
seed t4
sed -i 's/^tok-ficticio/tok-trocado/' "$RUN/dados/trakt-p1.txt"
sed -i 's/^tok-simkl-ficticio/tok-simkl-trocado/' "$RUN/dados/simkl-p1.txt"
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 4 (credenciais diferentes restauradas sem marca, nenhum POST, nota local recuperada): OK"

# 5) o mesmo bearer em outra epoca tambem perde o vinculo antigo
seed t5
sed -i 's/000000000001$/000000000091/' "$RUN/dados/trakt-p1.txt"
sed -i 's/000000000002$/000000000092/' "$RUN/dados/simkl-p1.txt"
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 5 (bearers identicos em novos pareamentos, nenhum POST): OK"

# 6) diario de versao anterior tem R/P mas nenhuma prova dos destinos
seed t6
JOURNAL=$(ls "$RUN/dados"/diario-pend-u*-p1.txt)
sed -i 's/\tV0.*$//' "$JOURNAL"
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 6 (R/P legado sem prova, nenhum POST, nota local recuperada): OK"

# 7) a marca corrompida ou ilegivel bloqueia so seu destino
for tipo in corrompida io; do
  seed "t7-$tipo"
  J=$(ls "$RUN/dados"/diario-pend-u*-p1.txt)
  M="${J/diario-pend-/diario-revog-}"
  M="${M%.txt}-d0.txt"
  if [ "$tipo" = io ]; then mkdir "$M"; else printf '1lixo\n' > "$M"; fi
  PROVBOOT_DIR="$RUN" "$out" 2
  sem_post 'api.trakt.tv'
  grep -q 'api.simkl.com/sync/ratings' "$CAP"
  if [ "$tipo" = io ]; then test -d "$M"; else test "$(cat "$M")" = '1lixo'; fi
  echo "cenario 7/$tipo (marca desconhecida preservada, somente Simkl enviou): OK"
done

# 8) pareamento de verdade com transportes ficticios e escrita da marca falha
seed t8
PROVBOOT_DIR="$RUN" PROVBOOT_FALHAR_MARCA=1 "$out" 5
sem_post 'sync/ratings'
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 8 (falha de escrita da marca, os dois pareamentos seguem, nenhum POST antes ou apos restart): OK"

# 9) controles de pareamento sem falha, publicando novas epocas locais
seed t9
PROVBOOT_DIR="$RUN" "$out" 5
sem_post 'sync/ratings'
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 9 (pareamentos locais confirmam epocas novas, pendencias anteriores ficam isoladas): OK"

# 10) os leitores aceitam arquivos de credenciais antigos sem liberar notas
seed t10
printf 'tok-ficticio\tclient-ficticio\n' > "$RUN/dados/trakt-p1.txt"
printf 'tok-simkl-ficticio\n' > "$RUN/dados/simkl-p1.txt"
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'sync/ratings'
echo "cenario 10 (credenciais legadas ativas sem epoca, nenhum POST): OK"

# Atualização de quem já usa os serviços. Mesmo bearer antes e depois do
# novo PIN/código. Só a nova nota, confirmada após o pareamento, pode sair.
RUN=$(mktemp -d)
mkdir "$RUN/dados"
CAP="$RUN/dados/captura.txt"
printf 'tok-ficticio\tclient-ficticio\trf-ficticio\t0\t0\t0\n' > "$RUN/dados/trakt-p1.txt"
printf 'tok-simkl-ficticio\n' > "$RUN/dados/simkl-p1.txt"
PROVBOOT_DIR="$RUN" "$out" nota-legada
sem_post 'sync/ratings'
PROVBOOT_DIR="$RUN" "$out" nota-reautorizada
test "$(grep -c 'api.trakt.tv/sync/ratings' "$CAP")" = 1
test "$(grep -c 'api.simkl.com/sync/ratings' "$CAP")" = 1
test "$(grep -c '"rating":8' "$CAP")" = 2
if grep -q '"rating":7' "$CAP"; then exit 1; fi
rm -rf "$RUN"
echo "upgrade (somente a nota nova confirmada depois do pareamento envia): OK"

seed_refresh() {
  RUN="${TMPDIR:-/tmp}/provboot-$1"
  rm -rf "$RUN"; mkdir -p "$RUN/dados"
  PROVBOOT_DIR="$RUN" PROVBOOT_TRAVAR=1 "$out" 6
  CAP="$RUN/dados/captura.txt"
  # Ajusta só o relógio da linha: os tokens e a prova vieram do pareamento.
  sed -i 's/^\([^[:space:]]*\t[^[:space:]]*\t[^[:space:]]*\t\)[0-9]*\t[0-9]*\t/\11\t2\t/' "$RUN/dados/trakt-p1.txt"
}

for corrida in normal perfil volta; do
  seed_refresh "t11-$corrida"
  flags_refresh=()
  if [ "$corrida" != normal ]; then
    printf 'tok-perfil-2\tclient-ficticio\n' > "$RUN/dados/trakt-p2.txt"
    flags_refresh=(PROVBOOT_SEGURAR_REFRESH="$corrida")
  fi
  env PROVBOOT_DIR="$RUN" "${flags_refresh[@]}" "$out" 7
  sem_post 'sync/ratings'
  PROVBOOT_DIR="$RUN" "$out" 2
  grep -q 'api.trakt.tv/sync/ratings' "$CAP"
  test "$(grep -c 'api.trakt.tv/sync/ratings' "$CAP")" = 1
  awk '
    /^POST / {trakt = /api[.]trakt[.]tv\/sync\/ratings$/}
    trakt && /Authorization: Bearer tok-ficticio-renovado$/ {bearer = 1}
    trakt && /"rating":8.*"imdb":"tt6601"/ {nota = 1}
    END {exit !(bearer && nota)}
  ' "$CAP"
  echo "cenario 11/$corrida (refresh legítimo, reinício e replay com bearer renovado): OK"
done

for origem in refresh-trocado importado epoca-antiga; do
  seed_refresh "t12-$origem"
  if [ "$origem" = refresh-trocado ]; then
    sed -i 's/\trf-ficticio\t/\trf-outra\t/' "$RUN/dados/trakt-p1.txt"
    token_esperado=tok-outra-renovado
  else
    cut -f1-6 "$RUN/dados/trakt-p1.txt" > "$RUN/credencial-importada"
    mv "$RUN/credencial-importada" "$RUN/dados/trakt-p1.txt"
    if [ "$origem" = epoca-antiga ]; then
      sed -i 's/$/\t00000000-0000-4000-8000-000000000099/' "$RUN/dados/trakt-p1.txt"
    fi
    token_esperado=tok-ficticio-renovado
  fi
  PROVBOOT_DIR="$RUN" "$out" 7
  grep -q "^$token_esperado" "$RUN/dados/trakt-p1.txt"
  PROVBOOT_DIR="$RUN" "$out" 2
  sem_post 'api.trakt.tv'
  grep -q 'api.simkl.com/sync/ratings' "$CAP"
  echo "cenario 12/$origem (token novo ativo com origem incerta, sem replay Trakt): OK"
done

seed_refresh t13
PROVBOOT_DIR="$RUN" "$out" 7
sed -i 's/^tok-ficticio-renovado/tok-trocado/' "$RUN/dados/trakt-p1.txt"
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'api.trakt.tv'
echo "cenario 13 (bearer substituído depois do refresh, mesmo selo no arquivo, sem replay Trakt): OK"

seed_refresh t14
PROVBOOT_DIR="$RUN" PROVBOOT_SEGURAR_REFRESH=perfil "$out" 8
test "$(cat "$RUN/dados/trakt-p1.txt")" = '!'
PROVBOOT_DIR="$RUN" "$out" 9
sem_post 'api.trakt.tv'
echo "cenario 14 (desconexão em paralelo com refresh, opt-out persiste e a nota local sobrevive): OK"

seed_refresh t14-falha-optout
PROVBOOT_DIR="$RUN" PROVBOOT_SEGURAR_REFRESH=perfil PROVBOOT_FALHAR_OPTOUT=1 "$out" 8
grep -q '^tok-ficticio[[:space:]]' "$RUN/dados/trakt-p1.txt"
PROVBOOT_DIR="$RUN" "$out" 7
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'api.trakt.tv'
echo "cenario 14/falha-optout (resposta em trânsito descartada e marca mantém nota revogada no reinício): OK"

seed_refresh t15
PROVBOOT_DIR="$RUN" "$out" 7
PROVBOOT_DIR="$RUN" PROVBOOT_NOVA_EPOCA=1 "$out" 5
sem_post 'api.trakt.tv'
PROVBOOT_DIR="$RUN" "$out" 2
sem_post 'api.trakt.tv'
echo "cenario 15 (novo pareamento depois do refresh, sem replay da autorização anterior): OK"

seed_recuperacao() {
  RUN=$(mktemp -d)
  mkdir "$RUN/dados"
  CAP="$RUN/dados/captura.txt"
  printf 'tok-ficticio\tclient-ficticio\trf-ficticio\t0\t0\t0\n' > "$RUN/dados/trakt-p1.txt"
  printf 'tok-simkl-ficticio\n' > "$RUN/dados/simkl-p1.txt"
  env PROVBOOT_DIR="$RUN" "$@" "$out" recuperacao-local
  sem_post 'sync/ratings'
}
confirmar() {
  env PROVBOOT_DIR="$RUN" PROVBOOT_RECUPERACAO=1 "$@" "$out" recuperacao-confirmar
}

seed_recuperacao
printf '7' > "$RUN/dados/simkl-remota"
printf '5' > "$RUN/dados/trakt-remota"
confirmar PROVBOOT_RECONECTAR=1 PROVBOOT_PERDER_RESPOSTA=1
test "$(grep -c 'api.trakt.tv/sync/ratings' "$CAP")" = 1
sem_post 'api.simkl.com/sync/ratings'
confirmar
confirmar PROVBOOT_RECIBO=1
test "$(grep -c 'api.trakt.tv/sync/ratings' "$CAP")" = 1
sem_post 'api.simkl.com/sync/ratings'
sem_post 'tt6602'
rm -rf "$RUN"
echo "confirmacao individual (Simkl ja tinha a nota, Trakt perdeu resposta, reinicio e cliques sem POST duplicado): OK"

seed_recuperacao
confirmar PROVBOOT_RECONECTAR=1
confirmar PROVBOOT_RECIBO=1
test "$(grep -c 'api.trakt.tv/sync/ratings' "$CAP")" = 1
test "$(grep -c 'api.simkl.com/sync/ratings' "$CAP")" = 1
sem_post 'tt6602'
rm -rf "$RUN"
echo "confirmacao individual (um POST por destino confirmado, outra nota fica local): OK"

seed_recuperacao PROVBOOT_EPISODIO=1
confirmar PROVBOOT_RECONECTAR=1 PROVBOOT_EPISODIO=1
confirmar PROVBOOT_EPISODIO=1 PROVBOOT_RECIBO=1
sem_post 'sync/ratings'
rm -rf "$RUN"
echo "confirmacao individual (episodio exato ja avaliado no Trakt, Simkl inaplicavel): OK"

for bloqueio in PROVBOOT_LEITURA_INVALIDA=1 'PROVBOOT_PAUSAR_LEITURA=1' \
    'PROVBOOT_PAUSAR_LEITURA=1 PROVBOOT_TROCAR_NA_LEITURA=1' \
    'PROVBOOT_PAUSAR_LEITURA=1 PROVBOOT_REVOGAR_NA_LEITURA=1'; do
  seed_recuperacao
  confirmar PROVBOOT_RECONECTAR=1 $bloqueio
  sem_post 'sync/ratings'
  rm -rf "$RUN"
  echo "confirmacao individual ($bloqueio impede POST): OK"
done

# P1-1: Simkl respostas HTTP 200 validas ({}, null, categoria omitida, anime) vs desconhecidas (-1)
simkl_envia() {
  local extra="$1" resp="$2" rotulo="$3"
  seed_recuperacao $extra
  confirmar PROVBOOT_RECONECTAR=1 PROVBOOT_SO_SIMKL=1 $extra PROVBOOT_SIMKL_RESPOSTA="$resp"
  test "$(grep -c 'api.simkl.com/sync/ratings' "$CAP")" = 1
  sem_post 'api.trakt.tv/sync/ratings'
  rm -rf "$RUN"
  echo "P1-1 simkl envia ($rotulo): OK"
}

simkl_ja_tem() {
  local extra="$1" resp="$2" rotulo="$3"
  seed_recuperacao $extra
  confirmar PROVBOOT_RECONECTAR=1 PROVBOOT_SO_SIMKL=1 PROVBOOT_ESPERAR_SEM_POST=1 $extra PROVBOOT_SIMKL_RESPOSTA="$resp"
  sem_post 'sync/ratings'
  confirmar PROVBOOT_SO_SIMKL=1 PROVBOOT_RECIBO=1 $extra
  sem_post 'sync/ratings'
  rm -rf "$RUN"
  echo "P1-1 simkl ja tem ($rotulo): OK"
}

simkl_bloqueia() {
  local st="$1" resp="$2" rotulo="$3"
  seed_recuperacao
  confirmar PROVBOOT_RECONECTAR=1 PROVBOOT_SO_SIMKL=1 PROVBOOT_ESPERAR_SEM_POST=1 \
    PROVBOOT_SIMKL_STATUS="$st" PROVBOOT_SIMKL_RESPOSTA="$resp"
  sem_post 'sync/ratings'
  rm -rf "$RUN"
  echo "P1-1 simkl falha segura ($rotulo): OK"
}

# ausencia comprovada: categorias relevantes presentes em forma de array
simkl_envia "" "{\"movies\":[],\"anime\":[]}" "filme ausente com prova"
simkl_envia "PROVBOOT_SERIE_TITULO=1" "{\"shows\":[],\"anime\":[]}" "serie ausente com prova"
simkl_envia "" "{\"movies\":[],\"anime\":[],\"shows\":null}" "categoria irrelevante null nao bloqueia"
# item observado em array valido com nota divergente: estado conhecido, envio informado
simkl_envia "PROVBOOT_SERIE_TITULO=1" "{\"anime\":[{\"user_rating\":5,\"anime\":{\"ids\":{\"imdb\":\"tt6601\"}}}]}" "anime com nota diferente"

# sem significado comprovado para GET /sync/ratings sem filtro: zero envios
simkl_bloqueia 200 "{}" "objeto vazio"
simkl_bloqueia 200 "null" "null literal"
simkl_bloqueia 200 "  null  " "null com espacos"
simkl_bloqueia 200 "{\"movies\":null,\"shows\":null,\"anime\":null}" "categorias null"
simkl_bloqueia 200 "{\"shows\":[]}" "categoria movies omitida"
simkl_bloqueia 200 "{\"movies\":[]}" "categoria shows omitida"
simkl_bloqueia 200 "{\"movies\":[],\"anime\":null}" "anime null para filme"

simkl_ja_tem "PROVBOOT_SERIE_TITULO=1" "{\"anime\":[{\"user_rating\":7,\"anime\":{\"ids\":{\"imdb\":\"tt6601\"}}}]}" "anime serie ja avaliada"
simkl_ja_tem "" "{\"anime\":[{\"user_rating\":7,\"anime\":{\"ids\":{\"imdb\":\"tt6601\"}}}]}" "anime filme ja avaliado"
simkl_ja_tem "PROVBOOT_SERIE_TITULO=1" "{\"shows\":[{\"user_rating\":7,\"show\":{\"ids\":{\"imdb\":\"tt6601\"}}}]}" "shows serie ja avaliada"

simkl_bloqueia 500 "{\"error\":\"server\"}" "HTTP 500"
simkl_bloqueia 401 "{\"error\":\"auth\"}" "HTTP 401"
simkl_bloqueia 204 "" "HTTP 204"
simkl_bloqueia 0 "__NULL__" "HTTP 0 rede"
simkl_bloqueia 200 "{\"error\":\"fixture\",\"movies\":[]}" "HTTP 200 error"
simkl_bloqueia 200 "{\"message\":\"busy\"}" "HTTP 200 objeto desconhecido"
simkl_bloqueia 200 "{\"movies\":[{\"user_rating\":7" "HTTP 200 truncado"
simkl_bloqueia 200 "{broken}" "HTTP 200 malformado"
simkl_bloqueia 200 "{\"movies\":[,]}" "HTTP 200 array malformado"
simkl_bloqueia 200 "{\"movies\":[123]}" "HTTP 200 item invalido"
simkl_bloqueia 200 "[]" "HTTP 200 array na raiz"
simkl_bloqueia 200 "123" "HTTP 200 numero na raiz"
simkl_bloqueia 200 "{\"movies\":123}" "HTTP 200 categoria nao-array"
simkl_bloqueia 200 "{\"anime\":{}}" "HTTP 200 anime objeto"
simkl_bloqueia 200 "nullx" "HTTP 200 nullx"

# 0002: desconexao em um perfil nao toca a fila do outro — os vinculos sao
# por perfil. mpseed escreve notas nos dois perfis (POSTs travados em voo),
# desconecta os dois provedores NO PERFIL 2 e sai; mpverify arranca no perfil 1.
seed mp2
printf 'tok-simkl-p2\t00000000-0000-4000-8000-000000000004\n' > "$RUN/dados/simkl-p2.txt"
printf 'tok-trakt-p2\tclient-ficticio\t\t0\t0\t0\t00000000-0000-4000-8000-000000000003\n' > "$RUN/dados/trakt-p2.txt"
PROVBOOT_DIR="$RUN" PROVBOOT_TRAVAR=1 "$out" mpseed 2>/dev/null
CAP="$RUN/dados/captura.txt"
rm -f "$CAP"
PROVBOOT_DIR="$RUN" "$out" mpverify 2>/dev/null
grep -q 'api.trakt.tv/sync/ratings' "$CAP" || { echo "FALHOU: fila trakt do perfil 1 purgada pela desconexao no perfil 2"; exit 1; }
grep -q 'api.simkl.com/sync/ratings' "$CAP" || { echo "FALHOU: fila simkl do perfil 1 purgada pela desconexao no perfil 2"; exit 1; }
grep -q '"rating":8' "$CAP" || { echo "FALHOU: nota do perfil 1 nao saiu"; exit 1; }
if grep -q '"rating":9' "$CAP"; then echo "FALHOU: nota do perfil desconectado saiu"; exit 1; fi
rm -rf "$RUN"
echo "cenario 16 (desconexao no perfil 2 preserva a fila do perfil 1; o desconectado nao envia): OK"

# 0004: falha na escrita da marca deixa o destino incerto; o novo pareamento
# bem-sucedido resolve a marca e destrava o envio neste perfil
seed inc1
PROVBOOT_DIR="$RUN" "$out" incerta 2>/dev/null
CAP="$RUN/dados/captura.txt"
grep -q '"rating":8' "$CAP" || { echo "FALHOU: destino segue bloqueado apos novo pareamento bem-sucedido"; exit 1; }
grep -q 'api.trakt.tv/sync/ratings' "$CAP" || { echo "FALHOU: trakt nao destravou apos pareamento"; exit 1; }
grep -q 'api.simkl.com/sync/ratings' "$CAP" || { echo "FALHOU: simkl nao destravou apos pareamento"; exit 1; }
rm -rf "$RUN"
echo "cenario 17 (novo pareamento bem-sucedido destrava o destino incerto): OK"

echo "tests/provboot: OK"
