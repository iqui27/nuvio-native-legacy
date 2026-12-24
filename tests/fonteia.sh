#!/bin/bash
# Ordenacao de fontes pelo worker de IA — ver tests/fonteia.c e src/fonteia.h.
#
#   bash tests/fonteia.sh
set -eu
cd "$(dirname "$0")/.."
cc -O1 -g -Wall -Wextra -Isrc src/fonteia.c tests/fonteia.c -o "${TMPDIR:-/tmp}/nuvio-fonteia-tests" -lpthread
"${TMPDIR:-/tmp}/nuvio-fonteia-tests"

# CONTRATO: disparo e aplicacao sao sempre sem espera e nunca no modo
# PRIMEIRA (a ordem curada no addon e escolha da pessoa).
corpo=$(awk '/^static void iaDisparo\(/,/^}/' src/streams.c)
if [ -z "$corpo" ]; then echo "fonteia: iaDisparo sumiu de streams.c"; exit 1; fi
if printf '%s' "$corpo" | grep -qE 'sleep|usleep|nanosleep|pthread_join|rede_postar'; then
  echo "fonteia: iaDisparo espera ou toca na rede no fio do play"; exit 1
fi
if ! printf '%s' "$corpo" | grep -q 'modo != FONTEAUTO_MELHOR'; then
  echo "fonteia: iaDisparo precisa respeitar o modo PRIMEIRA"; exit 1
fi
corpoA=$(awk '/^static void iaAplicar\(/,/^}/' src/streams.c)
if [ -z "$corpoA" ]; then echo "fonteia: iaAplicar sumiu de streams.c"; exit 1; fi
if printf '%s' "$corpoA" | grep -qE 'sleep|usleep|nanosleep|pthread_join|rede_postar|fonteia_consultar'; then
  echo "fonteia: iaAplicar nao pode esperar, tocar na rede nem disparar consulta"; exit 1
fi
# REGRESSAO das transicoes de contexto: a ordem de uma era nunca aplica na
# outra. Em PRIMEIRA a fila e a ordem curada no addon — intocavel mesmo com
# resposta pronta da era MELHOR; e o mapa morre com a geracao em que nasceu.
if ! printf '%s' "$corpoA" | grep -q 'ajustes_fonte_primeira'; then
  echo "fonteia: iaAplicar sem a guarda de modo — ordem da era MELHOR permutaria fila PRIMEIRA"; exit 1
fi
if ! printf '%s' "$corpoA" | grep -q 'listaGeracao == iaGer'; then
  echo "fonteia: iaAplicar sem a guarda de geracao — mapa de lista morta valeria na nova"; exit 1
fi
# e a invalidacao tem de vir antes da saida por modo no disparo: geracao nova
# em PRIMEIRA tambem aposenta o mapa
antesModo=${corpo%%modo != FONTEAUTO_MELHOR*}
if ! printf '%s' "$antesModo" | grep -q 'listaGeracao != iaGer'; then
  echo "fonteia: iaDisparo sai em PRIMEIRA antes de invalidar — carimbo velho esperando para valer"; exit 1
fi
# a consulta so sai com consentimento e medida real de vazao
# REGRESSAO da desconexao comprovada no Android: a consulta so existe se o
# ponto de entrada REAL do automatico passar por ela — stream_primeira_boa_sessao
# (app.c chama ele com tentativas 8; stream_play_candidata limita a fila a 1 e
# nunca dispara nada). Quem mover ou remover esta chamada derruba este contrato.
corpoEntrada=$(awk '/^int stream_primeira_boa_sessao\(/,/^}/' src/streams.c)
if [ -z "$corpoEntrada" ]; then echo "fonteia: stream_primeira_boa_sessao sumiu de streams.c"; exit 1; fi
# o disparo tem de vir ANTES da conferencia de cache em lote: e a janela
# natural que da a resposta chance real de valer na primeira verificacao
antes=${corpoEntrada%%cacheLoteConferir*}
if ! printf '%s' "$antes" | grep -q 'iaDisparo('; then
  echo "fonteia: iaDisparo precisa sair antes de cacheLoteConferir, senao a janela natural morre"; exit 1
fi
if ! printf '%s' "$corpoEntrada" | grep -q 'iaAplicar(fila'; then
  echo "fonteia: a fila do automatico nao recebe a ordem pronta — a consulta e inalcancavel no play"; exit 1
fi
if ! printf '%s' "$corpoEntrada" | grep -q 'iaSerie('; then
  echo "fonteia: o laco serial sem iaSerie nao reaplica a ordem na cauda"; exit 1
fi
if printf '%s' "$corpoEntrada" | grep -q 'fonteauto_primeira(fila'; then
  echo "fonteia: o laco serial voltou a fonteauto_primeira sem reaplicacao"; exit 1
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
corpo=$(awk '/^static void iaDisparo\(/,/^}/' src/streams.c)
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

# CONTRATO: a corrida paralela consulta a prioridade viva (iaPrioridadeCorrida
# via fonteparalela_soltando_prio) — o caso dos links diretos, em que a
# resposta do worker chega no meio da verificacao e tem de valer na decisao
# definitiva sem acrescentar espera. Sem o gancho, a recomendacao so valeria
# para tentativas seguintes (a lacuna comprovada no Android).
corpoEntrada=$(awk '/^int stream_primeira_boa_sessao\(/,/^}/' src/streams.c)
if ! printf '%s' "$corpoEntrada" | grep -q 'fonteparalela_soltando_prio' ||
   ! printf '%s' "$corpoEntrada" | grep -q 'iaPrioridadeCorrida'; then
  echo "fonteia: corrida paralela sem a prioridade viva do worker"; exit 1
fi
# a prioridade nunca pode pegar verTrava (a varredura a chama com a trava da
# corrida na mao — inversao de travas) nem esperar nada
corpoPrio=$(awk '/^static const int \*iaPrioridadeCorrida\(/,/^}/' src/streams.c)
[ -n "$corpoPrio" ] || { echo "fonteia: iaPrioridadeCorrida ausente"; exit 1; }
if printf '%s' "$corpoPrio" | grep -q 'verTrava\|rede_postar\|sleep\|esperarOrdem'; then
  echo "fonteia: iaPrioridadeCorrida nao pode bloquear nem pegar verTrava"; exit 1
fi
# sem ordem pronta a resposta e NULL — a corrida segue exatamente como antes
printf '%s' "$corpoPrio" | grep -q 'fonteia_ordem_pronta' || { echo "fonteia: prioridade sem consultar a ordem pronta"; exit 1; }
printf '%s' "$corpoPrio" | grep -q 'return NULL' || { echo "fonteia: prioridade sem fallback NULL"; exit 1; }
# as tres proibicoes no gancho: fonte publicada pela antecipada devolve NULL
# (trocar seria trocar fonte iniciada), preferida pregada fica na frente mesmo
# contra o worker, e a varredura nunca bloqueia numa pendente (a forma do scan
# com ordem so procura SERVE e nao tem o ramo de espera por prioridade)
printf '%s' "$corpoPrio" | grep -q 'antecipada' || { echo "fonteia: prioridade sem a guarda da fonte publicada"; exit 1; }
# a guarda da antecipada nao pode ser NULL seco (matava o fallback junto):
# tem de ser a semantica de pregada — posicao 0 intocavel, cauda no worker
if printf '%s' "$corpoPrio" | grep -q 'antecipada >= 0) return NULL'; then
  echo "fonteia: antecipada nao pode anular a prioridade da cauda (fallback)"; exit 1
fi
printf '%s' "$corpoPrio" | grep -q 'cx->antecipada >= 0' || { echo "fonteia: antecipada fora da semantica de pregada"; exit 1; }
printf '%s' "$corpoPrio" | grep -q 'cx->pin' || { echo "fonteia: prioridade sem a guarda da preferida pregada"; exit 1; }
# a prova de que a promovida pendente nao segura a decisao e comportamental,
# em tests/fonteparalela.c (caso 10: contraexemplo da espera) — estatico nao
# distingue a espera legitima (ninguem servindo) da proibida.
echo "fonteia: contrato da prioridade viva ok"

echo "fonteia: contrato de capacidades ok"
