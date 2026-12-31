// #342. Dados normalizados pelo provedor, separados dos marcadores de
// abertura e pos-creditos. Nunca deduzir o corte apenas pela duracao.
#ifndef NV_CENASENSIVEL_H
#define NV_CENASENSIVEL_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
  char imdb[24];  // ID do filme ou do episodio individual
  char corte[96]; // chave opaca do corte, sem truncamento
} CenaEdicao;

typedef struct {
  int64_t inicioMs, fimMs;
} CenaIntervalo;

typedef struct {
  CenaEdicao edicao;
  const CenaIntervalo *cenas;
  size_t quantidade;
} CenaMapa;

typedef struct {
  CenaEdicao edicao;
  int64_t duracaoMs, posicaoMs;
  int habilitado; // opt-in proprio, zero por padrao
} CenaReproducao;

typedef struct {
  CenaEdicao edicao;
  CenaIntervalo intervalo;
} CenaCartao;

// Candidato ao cartao no intervalo [inicio, fim). A UI guarda uma copia
// somente enquanto visivel. Ausencia de candidato devolve o cartao zerado.
int cenasensivel_oferecer(const CenaMapa *mapa, const CenaReproducao *atual,
                          CenaCartao *cartao);

// Somente no OK sobre o cartao visivel. Zero cancela o salto.
int64_t cenasensivel_confirmar(const CenaMapa *mapa, const CenaReproducao *atual,
                               const CenaCartao *visivel);
#endif
