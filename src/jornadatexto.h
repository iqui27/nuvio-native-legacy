// CURADORIA (fluxo07.pen, JuiBT): o que cada jornada e cada cristal E, em uma frase.
// So explica regra que o codigo ja cumpre; o porque de cada FILME vem de notasfilmes.h.
#ifndef NV_JORNADATEXTO_H
#define NV_JORNADATEXTO_H
#include "ajustes.h"
#include "caca.h"
#include "diario.h"
#include "notasfilmes.h"
#include <stdio.h>
#include "idioma.h"
#include <string.h>

static inline const char *jortxt_jornada(int tipo, long alvo, const char *lista) {
  static const struct { long id; const char *s; } SAGA[] = {     // ids de SAGAS[] (caca.c)
    { 119, "Uma história só, em três partes. Veja na ordem." },
    { 1241, "Oito filmes em dez anos. O elenco cresce junto com a história." },
    { 10, "Comece pelo de 1977, como o público viu pela primeira vez." },
    { 10194, "O primeiro longa todo feito em computador, e o que veio depois." },
    { 264, "Três filmes, um DeLorean e a mesma cidade em épocas diferentes." },
    { 2344, "Quatro filmes sobre desconfiar do que parece real." },
    { 230, "A família Corleone, de pai para filho, em três filmes." },
    { 263, "O Batman de Christopher Nolan, do começo ao fim, em três filmes." },
  };
  if (tipo == CACA_SAGA)
    for (size_t i = 0; i < sizeof SAGA / sizeof *SAGA; i++) if (SAGA[i].id == alvo) return i18n(SAGA[i].s);
  if (lista && strstr(lista, "oscar-melhor-filme")) return i18n("O melhor filme do ano, segundo a Academia, desde 1927.");
  if (lista && strstr(lista, "oscar-filme-internacional")) return i18n("O Oscar dos filmes que não são em inglês, do mundo todo.");
  switch (tipo) {
    case CACA_TOP_TMDB:   return i18n("Os filmes mais bem avaliados por quem usa o TMDB.");
    case CACA_SAGA:       return i18n("Uma história contada em vários filmes. Veja na ordem.");
    case CACA_DIRECAO:    return i18n("A obra inteira de quem dirige, do primeiro longa ao mais recente.");
    case CACA_ATUACAO:    return i18n("A carreira inteira de quem atua, filme a filme.");
    case CACA_MUSICA:     return i18n("Os filmes mais votados de quem compõe. Repare em como a música conduz cada um.");
    case CACA_FOTOGRAFIA: return i18n("Os filmes mais votados de quem fotografa. Repare na luz de cada um.");
    default:              return i18n("Uma lista que alguém montou porque estes filmes combinam.");
  }
}

// Por que este filme esta NESTA lista. So os premios tem motivo escrito; nas outras
// jornadas a frase da propria jornada ja responde.
static inline const char *jortxt_porque(const char *lista, const char *imdb) {
  return lista && strstr(lista, "oscar-") ? nota_filme(imdb, NOTA_PORQUE) : NULL;
}

// O que liga este filme a um que a pessoa JA viu: a mesma direcao, musica ou
// fotografia, pelas fichas. Sem ligacao de verdade, 0, e a coluna some.
static inline const char *jortxt_para_voce(const char *imdb) {
  static char de[16], s[320];
  static unsigned ger;
  static int idi = -1;
  const NotaFicha *f = nota_filme_ficha(imdb);
  unsigned g = diario_geracao(0);
  if (!f) return NULL;
  if (!strcmp(de, imdb) && ger == g && idi == ajustes_idioma()) return s[0] ? s : NULL;
  snprintf(de, sizeof de, "%s", imdb); ger = g; idi = ajustes_idioma(); s[0] = 0;
  int melhor = 3, n = diario_n_titulos(0);
  long long quando = 0;
  DiarioTitulo m = {0};
  for (int i = 0; i < n; i++) {
    DiarioTitulo t;
    const NotaFicha *o;
    if (!diario_titulo_i(0, i, &t) || t.tipo != DIARIO_FILME || !strcmp(t.id, imdb) || !(o = nota_filme_ficha(t.id))) continue;
    int k = f->direcao[0] && !strcmp(f->direcao, o->direcao) ? 0 : f->musica[0] && !strcmp(f->musica, o->musica) ? 1
            : f->fotografia[0] && !strcmp(f->fotografia, o->fotografia) ? 2 : 3;
    if (k > melhor || k == 3 || (k == melhor && t.ultimo <= quando)) continue;
    melhor = k; quando = t.ultimo; m = t;
  }
  char nome[160] = "";
  if (melhor == 3 || !diario_nome(m.id, nome, sizeof nome, NULL, NULL, 0) || !nome[0]) return NULL;
  if (melhor == 0) snprintf(s, sizeof s, i18n("%s também dirigiu %s, que você já viu."), f->direcao, nome);
  else if (melhor == 1) snprintf(s, sizeof s, i18n("%s também fez a música de %s, que você já viu."), f->musica, nome);
  else snprintf(s, sizeof s, i18n("%s também fotografou %s, que você já viu."), f->fotografia, nome);
  return s;
}

// Na ordem de FAM[] (conquistas.c): familia * 3 + linha. `fora`: o que a pessoa
// esperaria que contasse e nao conta.
typedef struct { const char *que, *fora; } JorTxtCristal;
static const JorTxtCristal JORTXT_CRISTAL[18] = {
  { "O começo de qualquer jornada. Basta um filme.", 0 },
  { "Uma saga vista inteira, do primeiro ao último filme.", "Pessoas e Oscars. Eles têm cristais próprios." },
  { "Uma lista do Trakt que alguém montou porque os filmes combinam. Pode ser sua ou de um amigo.", "Listas com menos de 10 filmes e os Oscars, que têm cristais próprios." },
  { "A obra inteira de quem dirige, do primeiro longa ao mais recente.", "Documentários e curtas, a menos que você os inclua nas opções da jornada." },
  { "Cinco filmes da mesma pessoa, na ordem em que saíram.", 0 },
  { "Três filmes seguidos da mesma pessoa, sem outro no meio.", 0 },
  { "Cada década conta uma vez. O cinema muda muito de uma para outra.", 0 },
  { "Cada país conta uma vez.", 0 },
  { "Filmes de antes de 1930, quando o cinema ainda aprendia a falar.", 0 },
  { "O melhor filme do ano, segundo a Academia, desde 1927.", 0 },
  { "Os filmes mais bem avaliados por quem usa o TMDB.", 0 },
  { "O Oscar dos filmes que não são em inglês, do mundo todo.", 0 },
  { "Os mesmos filmes que um amigo, cada um no seu ritmo.", 0 },
  { "Seus cristais aparecem para quem visita o seu perfil.", 0 },
};
#endif
