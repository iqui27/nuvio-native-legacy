#ifndef NV_CREDITOTOCA_H
#define NV_CREDITOTOCA_H
// CONTINUAR OU REVER NA FICHA DA PESSOA: a intencao de tocar anda com a
// identidade do titulo pedido. O credito quase nunca traz imdb e chega por um
// fio de rede, entao entre o OK e a pagina abrir cabe outro pedido, uma falha ou
// o Voltar. Uma bandeira solta tocava o titulo errado; esta so vale para o
// titulo que a pediu, e qualquer outro que abrir a gasta. tests/creditotoca.sh.
#include <stdio.h>
#include <string.h>

typedef struct { int vale, serie; long tmdb; char imdb[64]; } CreditoToca;

static inline int creditotoca_serie(const char *tipo) {
  return tipo && (!strcmp(tipo, "tv") || !strcmp(tipo, "series") || !strcmp(tipo, "show"));
}
static inline void creditotoca_limpar(CreditoToca *p) { memset(p, 0, sizeof *p); }
static inline void creditotoca_armar(CreditoToca *p, const char *imdb, long tmdb, const char *tipo) {
  creditotoca_limpar(p);
  snprintf(p->imdb, sizeof p->imdb, "%s", imdb ? imdb : "");
  p->tmdb = tmdb; p->serie = creditotoca_serie(tipo);
  p->vale = p->imdb[0] || tmdb > 0;
}
// Consome. 1 = o titulo que abriu e o filme pedido; 2 = a serie pedida. O tipo
// que manda e o do credito: o item do catalogo pode ainda estar como "anime".
// Filme e serie podem ter o mesmo numero no TMDB: sem imdb, o tipo tambem conta.
static inline int creditotoca_tomar(CreditoToca *p, const char *imdb, long tmdb, const char *tipo) {
  int ok = p->vale && (p->imdb[0] ? imdb && !strcmp(p->imdb, imdb)
                                  : tmdb == p->tmdb && tipo &&
                                    (!strcmp(tipo, "anime") || creditotoca_serie(tipo) == p->serie));
  if (ok) ok = p->serie || creditotoca_serie(tipo) ? 2 : 1;
  creditotoca_limpar(p);
  return ok;
}
#endif
