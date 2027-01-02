// NUVIO SENSE — MIXES REAIS (Onda 3 Lote F2).
//
// Mixes reais sobre o catalogo carregado: Comedia, Anos 90 (1990-1999) e
// Series aleatorias. Filtra pela politica antes do sorteio, preserva
// identidade de obra (tipo, id) e episodio (tipo, id, T, E, epVid) via
// tokens de catalogo sem jamais fabricar S01E01, evita repeticoes ate
// esgotar o conjunto elegivel e revalida antes de abrir ou fixar.
#ifndef NV_SENSEMIX_H
#define NV_SENSEMIX_H

#include <stddef.h>
#include "catalogo.h"
#include "farol.h"
#include "sensepolitica.h"

#define SENSE_MIX_MAX_ITENS 12

typedef enum {
  SENSE_MIX_COMEDIA = 0,
  SENSE_MIX_ANOS_90 = 1,
  SENSE_MIX_SERIES  = 2,
  SENSE_MIX_N       = 3
} SenseMixTipo;

typedef struct {
  int      catIdx;
  unsigned revisao;
  char     imdb[64];
  char     tipo[8];
  char     titulo[160];
  char     poster[NV_ARTE_URL_MAX];
  char     backdrop[512];
  char     genero[160];
  char     meta[96];
  int      temEp;
  int      temporada;
  int      episodio;
  char     epVid[64];
  char     epNome[120];
} SenseMixItem;

typedef struct {
  SenseMixTipo tipo;
  unsigned     semente;
  unsigned     revisao;
  int          totalElegiveis;
  int          n;
  SenseMixItem itens[SENSE_MIX_MAX_ITENS];
} SenseMixResultado;

// Chave estavel de fileira do usuario para o mix (`sense_usr_mix_*`).
const char *sensemix_tag_fileira(SenseMixTipo tipo);
// Chave PT (para i18n()) do rotulo do mix.
const char *sensemix_titulo_pt(SenseMixTipo tipo);

// Preenche `out` com ate SENSE_MIX_MAX_ITENS elegiveis sem repeticao ate
// esgotar o conjunto disponivel (troque `semente` ao sortear outro).
// Devolve out->n (0 quando nao ha candidatos elegiveis).
int sensemix_sortear(SenseMixTipo tipo, unsigned semente,
                     const SensePolitica *p, SenseMixResultado *out);

// Limpa o registro de itens ja sorteados (tipo < 0 limpa todos os mixes).
void sensemix_limpar_vistos(int tipo);

// Confirma no catalogo vivo e sob `p` um item sorteado. Atualiza `catIdxOut`
// (se != NULL) com o indice atual no catalogo. Para episodio selecionado,
// exige existencia real via token com correspondencia exata de T, E e epVid.
// Devolve 1 se valido, 0 se os dados mudaram ou a politica passou a impedir.
int sensemix_revalidar_item(SenseMixTipo tipo, const SenseMixItem *slot,
                            const SensePolitica *p, int *catIdxOut);

// Revalida todos os slots de `res`, compactando removidos e atualizando
// `catIdx`/`revisao`. Devolve res->n restante.
int sensemix_revalidar_resultado(SenseMixResultado *res,
                                 const SensePolitica *p);

// Converte `res` revalidado em `FarolUsrItem` (ate FAROL_USR_FIL_ITENS).
int sensemix_para_usr_itens(const SenseMixResultado *res,
                            FarolUsrItem *dst, int cap);

#endif
