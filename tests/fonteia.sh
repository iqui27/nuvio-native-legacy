#!/bin/bash
# Ordenacao de fontes pelo worker de IA — ver tests/fonteia.c e src/fonteia.h.
#
#   bash tests/fonteia.sh
set -eu
cd "$(dirname "$0")/.."
cc -O1 -g -Wall -Wextra -Isrc src/fonteia.c tests/fonteia.c -o "${TMPDIR:-/tmp}/nuvio-fonteia-tests" -lpthread
"${TMPDIR:-/tmp}/nuvio-fonteia-tests"

# CONTRATO: a aplicacao na fila do play e sempre sem espera e nunca no modo
# PRIMEIRA (a ordem curada no addon e escolha da pessoa).
corpo=$(awk '/^static void iaPasso\(/,/^}/' src/streams.c)
if [ -z "$corpo" ]; then echo "fonteia: iaPasso sumiu de streams.c"; exit 1; fi
if printf '%s' "$corpo" | grep -qE 'sleep|usleep|nanosleep|pthread_join|rede_postar'; then
  echo "fonteia: iaPasso espera ou toca na rede no fio do play"; exit 1
fi
if ! printf '%s' "$corpo" | grep -q 'modo != FONTEAUTO_MELHOR'; then
  echo "fonteia: iaPasso precisa respeitar o modo PRIMEIRA"; exit 1
fi
# a consulta so sai com consentimento e medida real de vazao
corpo2=$(awk '/^void fonteia_consultar\(/,/^}/' src/fonteia.c)
if ! printf '%s' "$corpo2" | grep -q 'farolconsent_llm_ativo'; then
  echo "fonteia: consulta sem o portao de consentimento"; exit 1
fi
if ! printf '%s' "$corpo2" | grep -q 'vazaoMbps <= 0.0'; then
  echo "fonteia: consulta sem medida de vazao"; exit 1
fi
# nada de campos proibidos no pedido: url/cabecalho nunca entram no JSON
if grep -qE '"(url|link|headers|cabecalhos|token|posicao|historico)"' src/fonteia.c; then
  echo "fonteia: campo proibido no pedido"; exit 1
fi
echo "fonteia: contrato de streams.c ok"
