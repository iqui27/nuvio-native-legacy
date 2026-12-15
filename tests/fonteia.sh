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
# REGRESSAO da desconexao comprovada no Android: a consulta so existe se o
# ponto de entrada REAL do automatico passar por ela — stream_primeira_boa_sessao
# (app.c chama ele com tentativas 8; stream_play_candidata limita a fila a 1 e
# nunca dispara nada). Quem mover ou remover esta chamada derruba este contrato.
corpoEntrada=$(awk '/^int stream_primeira_boa_sessao\(/,/^}/' src/streams.c)
if [ -z "$corpoEntrada" ]; then echo "fonteia: stream_primeira_boa_sessao sumiu de streams.c"; exit 1; fi
if ! printf '%s' "$corpoEntrada" | grep -q 'iaPasso('; then
  echo "fonteia: stream_primeira_boa_sessao nao passa por iaPasso — a consulta e inalcancavel no play"; exit 1
fi
if printf '%s' "$corpoEntrada" | grep -q 'iaPasso.*verTrava'; then
  echo "fonteia: iaPasso nao pode ser chamado com a verTrava na mao (ele tranca dentro)"; exit 1
fi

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

# BANCADA: custo da decisao de play com API simulada instantanea, lenta e
# fora do ar — a propriedade zero-delay medida, nao assumida.
if [ -f tests/fonteia_bench.c ]; then
  cc -O1 -g -Wall -Wextra -Isrc src/fonteia.c tests/fonteia_bench.c -o "${TMPDIR:-/tmp}/fonteia_bench" -lpthread 2>/dev/null
  "${TMPDIR:-/tmp}/fonteia_bench" || exit 1
fi

# CONTRATO: as capacidades do pedido vem da mesma fonte das regras de
# compatibilidade (stream_capacidades/stream_decoder4k) e o codec da
# candidata do mesmo codecDaFonte — nunca de deteccao paralela divergente.
corpo=$(awk '/^static void iaPasso\(/,/^}/' src/streams.c)
if ! printf '%s' "$corpo" | grep -q 'stream_capacidades'; then
  echo "fonteia: capacidades fora da fonte das regras de compatibilidade"; exit 1
fi
if ! printf '%s' "$corpo" | grep -q 'stream_decoder4k'; then
  echo "fonteia: decoder4k fora da fonte das regras de compatibilidade"; exit 1
fi
corpo3=$(awk '/^static void iaExtrair\(/,/^}/' src/streams.c)
if ! printf '%s' "$corpo3" | grep -q 'codecDaFonte'; then
  echo "fonteia: codec da candidata fora do codecDaFonte"; exit 1
fi
echo "fonteia: contrato de capacidades ok"
