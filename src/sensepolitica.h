// NUVIO SENSE — POLITICA DE RECOMENDACAO E SOFA (Onda 3 Lote C + D).
//
// Modulo puro: sem SDL, sem rede, sem disco, sem malloc/free, sem
// TLS por thread e sem logs. Avalia filtragem (infantil, Noite em familia,
// regras permanentes e frase livre), pontuacao de equilibrio entre perfis do
// sofa (somente generos, temas, decadas, idiomas e duracoes agregadas; nunca
// pessoas/recusados/historico) e ordenacao deterministica por menor afinidade
// seguida da media.
#ifndef NV_SENSEPOLITICA_H
#define NV_SENSEPOLITICA_H

#include <stddef.h>
#include <stdint.h>
#include "catalogo.h"
#include "farolgosto.h"
#include "senseregras.h"

#define SENSE_SOFA_MAX 8

typedef struct {
  int32_t id;
  int16_t peso;
} SenseAfinProj;

// Projecao imutavel somente de dimensoes agregadas permitidas no sofa.
typedef struct {
  int           indice;
  int           nGen, nTema, nDec, nIdi, nDur;
  SenseAfinProj gen[FG_GENERO_N];
  SenseAfinProj tema[FG_TEMA_N];
  SenseAfinProj dec[FG_DECADA_N];
  SenseAfinProj idi[FG_IDIOMA_N];
  SenseAfinProj dur[FG_DURACAO_N];
} SensePerfilProj;

typedef struct {
  int                    infantil;
  int                    familia;
  int                    nPerfis;
  const SensePerfilProj *perfis;
  SenseRegras            regras;
  char                   idiomaAudio[8];
} SensePolitica;

// Recipiente autocontido na pilha/chamador com `pol.perfis -> buf`.
typedef struct {
  SensePolitica   pol;
  SensePerfilProj buf[SENSE_SOFA_MAX];
} SensePoliticaSnap;

void sensepolitica_atual(SensePoliticaSnap *snap);
int  sensepolitica_tem_restricao_dura(const SensePolitica *p);
int  sensepolitica_item_tem_dublado(const CatItem *ci, const char *idiomaPref);
int  sensepolitica_permite(const SensePolitica *p, const CatItem *ci);
int  sensepolitica_bonus(const SensePolitica *p, const CatItem *ci);
int  sensepolitica_bonus_ficha(const SensePolitica *p, const CatItem *ci,
                               const void *fichaOpt);
int  sensepolitica_ordenar_sofa(const SensePolitica *p,
                                const CatItem *const *itens,
                                int *indices, int n);

#endif
