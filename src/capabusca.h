// A cara de uma pesquisa recente na TV (Busca e Spotlight): a capa guardada; senao, o
// titulo de mesmo nome que ja esta no catalogo; senao, nada (quem desenha poe o relogio).
#ifndef NV_CAPABUSCA_H
#define NV_CAPABUSCA_H
#include <stdio.h>
#include <string.h>
#include "buscanorm.h"
#include "buscasrec.h"
#include "catalogo.h"
#include "perfilregras.h"

// 1 = foto de pessoa (redonda). `arte` e `sub` vazios quando nao ha.
static inline int capabusca(int i, char *arte, size_t na, char *sub, size_t ns) {
  const BuscaCapa *c = buscasrec_capa(i);
  char alvo[160], nome[320];
  arte[0] = sub[0] = 0;
  if (c) { snprintf(arte, na, "%s", c->arte); snprintf(sub, ns, "%s", c->sub); return c->redonda; }
  busca_normalizar(buscasrec_termo(i), alvo, sizeof alvo);
  for (int k = 0; k < cat_n(); k++) {
    const CatItem *ci = cat_item(k);
    if (!ci || !ci->poster[0] || !perfil_regra_busca(ci->classificacao)) continue;
    busca_normalizar(ci->titulo, nome, sizeof nome);
    if (strcmp(nome, alvo)) continue;
    snprintf(arte, na, "%s", ci->poster);
    if (strspn(ci->meta, "0123456789") == 4) snprintf(sub, ns, "%.4s", ci->meta);
    return 0;
  }
  return 0;
}
#endif
