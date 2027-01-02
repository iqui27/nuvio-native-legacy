#!/bin/bash
# As pecas da Ilha e do player andam no passo do quadro, nao em ms inteiros.
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp "${TMPDIR:-/tmp}/nuvio-anim-relogio.XXXXXX")
trap 'rm -f "$bin"' EXIT
cc tests/anim_relogio.c -Isrc -o "$bin" -O1 -g -Wall -Wextra -lm
"$bin"
# Nenhuma delas volta a medir o proprio intervalo.
if grep -nE '/ 1000\.0f : (0?\.016f|1\.0f / 60|0\.0f)|< 200 \? fminf' \
    src/ilha.c src/pl*.c src/pl*.inc src/pausao* src/legendasui* src/folhaplr.c src/faixas* src/streams* \
    src/episodios* src/aovivoui.c src/dvtelaui.c src/estatvivoui.c src/recenviar* src/reacao* ||
   grep -nE 'fminf\(.*agoraUlt - [a-z]+\) / 1000\.0f, 0?\.05f\) : 0' src/juntosplateia.inc; then
  echo "FALHA: intervalo proprio em ms inteiros; use anim_passo_peca" >&2; exit 1
fi
echo "ok: sem intervalo proprio nas pecas da Ilha e do player"
