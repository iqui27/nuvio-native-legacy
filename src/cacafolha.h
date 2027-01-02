// A caca na folha da ilha: o que a pessoa ja viu, os anos, o fio em segmentos e o
// proximo filme. A conquista ganha (caca.c) e o "Caçando" (filmo.c) usam os mesmos.
#ifndef NV_CACAFOLHA_H
#define NV_CACAFOLHA_H
#include "caca.h"
#include "idioma.h"
#include "ilhaacao.h"
#include <stdio.h>

typedef struct { char linha[96], anos[64], falta[128], chave[96]; CacaFilme filme; } CacaFolha;

static inline void cacafolha_por(int i, const CacaInfo *c, IlhaAcao *a, CacaFolha *b) {
  b->anos[0] = b->falta[0] = 0;
  snprintf(b->linha, sizeof b->linha, i18n("Você viu %d de %d filmes"), c->vistos, c->total);
  if (c->anoIni > 0) snprintf(b->anos, sizeof b->anos, i18n("Filmes de %ld a %ld"), c->anoIni, c->anoFim);
  caca_chave(c->tipo, c->alvo, c->lista, b->chave, sizeof b->chave);
  if (c->total > 0) a->linha = b->linha;
  a->onde = b->anos;
  a->vistos = c->vistos; a->total = c->total;
  if (caca_proximo_filme(i, &b->filme) >= 0 && b->filme.titulo[0]) {
    if (b->filme.data > 0) snprintf(b->falta, sizeof b->falta, "%s \xc2\xb7 %ld", b->filme.titulo, b->filme.data / 10000);
    else snprintf(b->falta, sizeof b->falta, "%s", b->filme.titulo);
    a->faltaTitulo = b->falta; a->faltaArte = b->filme.poster;
  }
  a->abre = ILHAACAO_ABRE_CACA; a->alvo = b->chave;
}
#endif
