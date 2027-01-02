#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
# mktemp, nao caminho previsivel: outro usuario local nao pode plantar nada
# no diretorio onde o executavel de teste e compilado e rodado.
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nv-dados-ordem-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/appdir" "$tmp/temp/nuvio"

# O -D precisa escapar as aspas para chegar literal ao compilador.
${CC:-cc} -std=c11 -D_DEFAULT_SOURCE -pthread -Wall -Wextra -Werror \
  -DNV_DADOS_TEMP_DIR="\"$tmp/temp\"" \
  tests/dados_ordem_persistencia.c -o "$tmp/ordem"

# 1. As duas gravaveis: a pasta do app vence (era o temp que vencia — #1183).
"$tmp/ordem" "$tmp/appdir" espera-arte

# 2. dirArte inutilizavel (um arquivo comum no caminho): o temp e a reserva.
printf 'sou um arquivo, nao uma pasta' > "$tmp/arte-arquivo"
"$tmp/ordem" "$tmp/arte-arquivo" espera-temp

echo "PASS dados_ordem_persistencia"
