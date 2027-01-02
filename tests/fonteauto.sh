#!/bin/bash
# Issue #130: quantas URLs a escolha automatica toca. Ver tests/fonteauto.c.
#
#   bash tests/fonteauto.sh
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonteauto.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -O1 -g -Wall -Wextra -Isrc src/fonteauto.c tests/fonteauto.c -o "$dir/teste"
"$dir/teste"

# CONTRATO: a verificacao de filme nao volta a abrir fios. O lote paralelo de
# 4 fios era a causa dos 6 arquivos no TorBox; quem trouxer o paralelismo de
# volta por velocidade tem de passar por este teste e pelo comentario de
# streams.c antes. (O paralelismo de 2.0.2, so para fontes ja em cache no debrid, mora em
# fonteparalela.c e e chamado por stream_primeira_boa atras do ajuste; ver
# tests/fonteparalela.sh.)
corpo=$(awk '/^int stream_primeira_boa_sessao\(/,/^}/' src/streams.c)
if [ -z "$corpo" ]; then echo "fonteauto: stream_primeira_boa sumiu de streams.c"; exit 1; fi
if printf '%s' "$corpo" | grep -q 'pthread_create'; then
  echo "fonteauto: stream_primeira_boa voltou a criar fios (issue #130)"; exit 1
fi
if ! printf '%s' "$corpo" | grep -q 'iaSerie('; then
  echo "fonteauto: stream_primeira_boa nao passa pela verificacao em serie"; exit 1
fi
awk '/^static int iaSerie\(/,/^}/' src/streams.c > "$dir/serie.inc"
if grep -q 'pthread_create' "$dir/serie.inc"; then
  echo "fonteauto: a verificacao em serie voltou a criar fios (issue #130)"; exit 1
fi
cc -O1 -g -Wall -Wextra -Isrc -I"$dir" -DFONTE_SERIE_REAL src/fonteauto.c tests/fonteauto.c -o "$dir/serie"
"$dir/serie"
echo "fonteauto: contrato de streams.c ok"
