#!/bin/sh
# Reinicio DE PROCESSO do journal do Diario, com persistencia real em
# diretorio de teste (complemento do reinicio simulado de diariopend.sh).
set -eu
cd "$(dirname "$0")/.."
if [ "${SANITIZE:-0}" = 1 ]; then
  flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
else
  flags=
fi
out="$(mktemp "${TMPDIR:-/tmp}/nuvio-diariopend-restart-bin-XXXXXX")"
# shellcheck disable=SC2086
cc $flags -DDIARIO_PEND_RETRY_S=1 -DDIARIO_MAX=32 \
  src/diario.c src/diarionomes.c src/jsw.c tests/diariopend_restart.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -lpthread
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-diariopend-restart-XXXXXX")"
trap 'rm -rf "$tmp" "$out"' EXIT
export NUVIO_DIARIO_RESTART_DADOS="$tmp"
"$out" fase1
echo prova-journal-em-disco-apos-fim-do-processo-1:
ls "$tmp"/diario-pend-u*-p1.txt 2>/dev/null || echo "  (ausente — FALHA)"
"$out" fase2
echo prova-diario-real-apos-replay:
ls "$tmp"/diario-u*-p1.txt 2>/dev/null || echo "  (ausente — FALHA)"
"$out" fase3
NUVIO_FALHAR_GRAV=1 "$out" fase4
NUVIO_FALHAR_GRAV=1 "$out" fase5
"$out" fase6
"$out" fase7
mkdir "$tmp/nova"
export NUVIO_DIARIO_RESTART_DADOS="$tmp/nova"
"$out" nova-crash
NUVIO_FALHAR_LEITURA=1 "$out" nova-incerta
"$out" nova-replay
"$out" nova-disco
mkdir "$tmp/transitoria"
export NUVIO_DIARIO_RESTART_DADOS="$tmp/transitoria"
"$out" nova-crash
"$out" nova-leitura-transitoria
mkdir "$tmp/remota" "$tmp/local"
export NUVIO_DIARIO_RESTART_DADOS="$tmp/remota"
"$out" nova-crash
NUVIO_FALHAR_CANCELAR=1 "$out" nova-remocao-remota
"$out" nova-ausente
export NUVIO_DIARIO_RESTART_DADOS="$tmp/local"
NUVIO_FALHAR_CANCELAR=1 "$out" nova-crash-apagada
"$out" nova-ausente
echo "diariopend_restart: ok"
