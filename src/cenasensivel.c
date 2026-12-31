#include "cenasensivel.h"
#include <string.h>

static int mesma_edicao(const CenaEdicao *a, const CenaEdicao *b) {
  if (!memchr(a->imdb, 0, sizeof a->imdb) || strncmp(a->imdb, "tt", 2)) return 0;
  const char *numero = a->imdb + 2;
  if (strlen(numero) < 7 || strspn(numero, "0123456789") != strlen(numero)) return 0;
  return a->corte[0] && memchr(a->corte, 0, sizeof a->corte) &&
         !strncmp(a->imdb, b->imdb, sizeof a->imdb) &&
         !strncmp(a->corte, b->corte, sizeof a->corte);
}

int cenasensivel_oferecer(const CenaMapa *mapa, const CenaReproducao *atual,
                          CenaCartao *cartao) {
  if (!cartao) return 0;
  *cartao = (CenaCartao){0};
  if (!atual || !atual->habilitado || !mapa || !mapa->cenas ||
      !mesma_edicao(&mapa->edicao, &atual->edicao)) return 0;

  const CenaIntervalo *ativa = NULL;
  for (size_t i = 0; i < mapa->quantidade; ++i) {
    const CenaIntervalo *cena = &mapa->cenas[i];
    if (cena->inicioMs < 0 || cena->fimMs > atual->duracaoMs ||
        atual->posicaoMs < cena->inicioMs || atual->posicaoMs >= cena->fimMs)
      continue;
    // Duas cenas distintas no instante atual tornam o alvo ambiguo.
    if (ativa && (ativa->inicioMs != cena->inicioMs || ativa->fimMs != cena->fimMs))
      return 0;
    ativa = cena;
  }
  if (!ativa) return 0;
  *cartao = (CenaCartao){mapa->edicao, *ativa};
  return 1;
}

int64_t cenasensivel_confirmar(const CenaMapa *mapa, const CenaReproducao *atual,
                               const CenaCartao *visivel) {
  CenaCartao candidato;
  if (!visivel || !cenasensivel_oferecer(mapa, atual, &candidato) ||
      !mesma_edicao(&candidato.edicao, &visivel->edicao) ||
      candidato.intervalo.inicioMs != visivel->intervalo.inicioMs ||
      candidato.intervalo.fimMs != visivel->intervalo.fimMs) return 0;
  return candidato.intervalo.fimMs;
}
