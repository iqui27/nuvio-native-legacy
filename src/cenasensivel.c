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

static int mesmo_cartao(const CenaCartao *a, const CenaCartao *b) {
  return mesma_edicao(&a->edicao, &b->edicao) &&
         a->intervalo.inicioMs == b->intervalo.inicioMs &&
         a->intervalo.fimMs == b->intervalo.fimMs;
}

int cenasensivel_quadro(CenaQuadro *quadro, const CenaMapa *mapa,
                        const CenaReproducao *atual, int64_t agoraMs, int osd,
                        int focado, CenaCartao *cartao) {
  CenaCartao candidato;
  if (cartao) *cartao = (CenaCartao){0};
  if (!quadro) return 0;
  if (agoraMs < 0 || !cenasensivel_oferecer(mapa, atual, &candidato)) {
    *quadro = (CenaQuadro){0};
    return 0;
  }
  if (!quadro->ativo || !mesmo_cartao(&quadro->cartao, &candidato) ||
      agoraMs < quadro->desdeMs) {
    quadro->cartao = candidato;
    quadro->desdeMs = agoraMs;
    quadro->ativo = 1;
  }
  if (focado) quadro->desdeMs = agoraMs;
  quadro->visivel = (agoraMs - quadro->desdeMs < CENA_CARTAO_MS) || osd;
  if (!quadro->visivel) return 0;
  if (cartao) *cartao = quadro->cartao;
  return 1;
}

int64_t cenasensivel_ok(const CenaQuadro *quadro, const CenaMapa *mapa,
                        const CenaReproducao *atual) {
  if (!quadro || !quadro->visivel) return 0;
  return cenasensivel_confirmar(mapa, atual, &quadro->cartao);
}
