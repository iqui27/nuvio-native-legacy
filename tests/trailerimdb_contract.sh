#!/usr/bin/env bash
# Contrato da fonte IMDb na #844: a API exige x-imdb-client-name, mas o nome
# enviado e o do proprio app — nunca o cliente web de terceiros. Recusa HTTP
# fica fora do cache de ausencia e o autoplay Home/detail nao inventa
# alternativa nao autorizada. O comportamento de rede fica no teste com dubles
# em tests/trailerimdb.c.
set -euo pipefail
cd "$(dirname "$0")/.."

grep -q 'x-imdb-client-name: nuvio' src/trailerimdb.c
if grep -R -n 'x-imdb-client-name: imdb' src/trailerimdb.c; then
  echo 'contrato imdb: identificacao de cliente web de terceiros presente' >&2
  exit 1
fi
grep -q 'rede_baixar_st(consulta, 15, cabs, &statusHttp)' src/trailerimdb.c
if grep -q 'rede_baixar_com(consulta, 15, cabs)' src/trailerimdb.c; then
  echo 'contrato imdb: leitura sem status voltou' >&2
  exit 1
fi
grep -q 'if (respostaCompletaOk) {' src/trailerimdb.c
grep -q 'temErroLogico' src/trailerimdb.c
grep -q 'edgesCompleto(videos, fimVideos)' src/trailerimdb.c
grep -q 'arrayCadaObjeto(urls, fimUrls, playbackCompleto)' src/trailerimdb.c
grep -q 'gravarDisco(e);' src/trailerimdb.c
grep -q 'e->erroAte = (long)time(NULL) + NV_TRAILERIMDB_ERRO_S;' src/trailerimdb.c
grep -q 'e->erroAte > (long)time(NULL)' src/trailerimdb.c

# Sem fonte depois da janela, o hero termina a tentativa e fica a arte; a
# navegacao do carrossel nao depende de video.
hero=$(sed -n '/Sem fonte depois do orçamento/,/heroTrailerFade = 0.0f;/p' src/home.c)
[[ -n $hero ]]
grep -q 'fica a arte' <<<"$hero"
grep -q 'heroTrailerTentado = 1' <<<"$hero"

# O autoplay da pagina so abre player quando trailerFonte devolve uma URL;
# sem URL nao ha video nem bloqueio da navegacao.
detalhe=$(sed -n '/const char \*u = trailerFonte(0, &qual, 0);/,/#ifdef __EMSCRIPTEN__/p' src/detail.c)
[[ -n $detalhe ]]
grep -q 'if (u)' <<<"$detalhe"
grep -q 'trailerTentado = 1' <<<"$detalhe"

# A correcao da #844 nao reintroduz o fallback automatico Trailerio na
# Home/detail enquanto nao houver fonte independente autorizada/configurada
# com midia propria ou licenciada.
if grep -q 'trailer_abrir_trailerio_fundo' src/home.c src/detail.c src/trailer.c src/trailer.h 2>/dev/null; then
  echo 'contrato imdb: fallback automatico Trailerio presente fora do fluxo manual legado' >&2
  exit 1
fi

echo 'trailerimdb contract: PASS'
