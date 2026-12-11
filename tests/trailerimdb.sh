#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Offline: o transporte e um duble de link com resposta sintetica fixa.
set -eu
cd "$(dirname "$0")/.."

confere_restart() {
  bin="$1"
  rotulo="$2"
  base=$(mktemp -d "${TMPDIR:-/tmp}/trailerimdb-cache.XXXXXX")
  echo "--- reinicio/cache $rotulo ---"
  for espec in erro-graphql:tt2021001 incompleto:tt2021002 ilegivel:tt2021003 sem-titulo:tt2021004 sem-playback:tt2021005 playback-incompleto:tt2021006; do
    modo=${espec%%:*}
    id=${espec#*:}
    rm -rf "$base/trailer"
    out=$(TRAILER_TEST_DIR="$base" TRAILER_TEST_ONESHOT=1 TRAILER_TEST_MODE="$modo" TRAILER_TEST_ID="$id" "$bin")
    echo "$out"
    echo "$out" | grep -q 'pedidos=1'
    [ ! -e "$base/trailer/$id" ] || { echo "FALHOU: $modo gravou cache na primeira execucao" >&2; exit 1; }
    out=$(TRAILER_TEST_DIR="$base" TRAILER_TEST_ONESHOT=1 TRAILER_TEST_MODE="$modo" TRAILER_TEST_ID="$id" "$bin")
    echo "$out"
    echo "$out" | grep -q 'pedidos=1'
    [ ! -e "$base/trailer/$id" ] || { echo "FALHOU: $modo gravou cache apos reinicio" >&2; exit 1; }
    echo "ok  $modo nao persiste ausencia apos reinicio"
  done

  rm -rf "$base/trailer"
  id=tt2021010
  out=$(TRAILER_TEST_DIR="$base" TRAILER_TEST_ONESHOT=1 TRAILER_TEST_MODE=ausente TRAILER_TEST_ID="$id" "$bin")
  echo "$out"
  echo "$out" | grep -q 'pedidos=1'
  [ -f "$base/trailer/$id" ] || { echo 'FALHOU: ausencia valida nao persistiu' >&2; exit 1; }
  expira=$(awk 'NR==1 { print $1 }' "$base/trailer/$id")
  agora=$(date +%s)
  [ "$expira" -gt "$agora" ] || { echo "FALHOU: ausencia persistiu sem validade futura ($expira <= $agora)" >&2; exit 1; }
  out=$(TRAILER_TEST_DIR="$base" TRAILER_TEST_ONESHOT=1 TRAILER_TEST_MODE=ausente TRAILER_TEST_ID="$id" "$bin")
  echo "$out"
  echo "$out" | grep -q 'pedidos=0'
  echo 'ok  ausencia valida persiste e evita rede apos reinicio'
  rm -rf "$base"
}

cc -O1 -g -Wall -DNV_TRAILERIMDB_ERRO_S=2 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 src/trailerimdb.c src/perfiltv.c src/js.c tests/trailerimdb.c -L/opt/homebrew/lib -lSDL2 -lpthread -o ${TMPDIR:-/tmp}/nuvio-trailerimdb-tests
${TMPDIR:-/tmp}/nuvio-trailerimdb-tests "${1:-tt2012616}"
confere_restart ${TMPDIR:-/tmp}/nuvio-trailerimdb-tests host

# A issue #844 e do Android TV: o mesmo caminho, compilado com o alvo nativo
# Android e alimentado somente pelos dubles acima.
cc -O1 -g -Wall -DNV_ANDROID -DNV_TRAILERIMDB_ERRO_S=2 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 src/trailerimdb.c src/perfiltv.c src/js.c tests/trailerimdb.c -L/opt/homebrew/lib -lSDL2 -lpthread -o ${TMPDIR:-/tmp}/nuvio-trailerimdb-tests-android
echo '--- NV_ANDROID ---'
${TMPDIR:-/tmp}/nuvio-trailerimdb-tests-android "${1:-tt2012616}"
confere_restart ${TMPDIR:-/tmp}/nuvio-trailerimdb-tests-android android
