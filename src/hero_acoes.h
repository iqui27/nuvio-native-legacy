#ifndef NV_HERO_ACOES_H
#define NV_HERO_ACOES_H

#include "ajustes.h"
#include "catalogo.h"
#include <string.h>

// #797: acoes disponiveis no destaque da TV, sem impor ordem de foco.
typedef enum { HERO_SEM_PLAY, HERO_ASSISTIR, HERO_CONTINUAR } HeroReproducao;
typedef enum { HERO_SEM_LISTA, HERO_SALVAR, HERO_SALVO } HeroBiblioteca;
typedef struct {
  int verTitulo;
  HeroReproducao reproducao;
  HeroBiblioteca biblioteca;
} HeroAcoes;

// Resolver na troca do destaque, revisao do catalogo ou mudanca de preferencias.
// A consulta por titulo inclui copias de episodios e pode percorrer o catalogo.
// Reconsultar antes de alternar a lista, pois a fonte ou o perfil pode mudar.
static inline HeroAcoes hero_acoes_tv(const CatItem *item, int visivel, int optIn,
                                     int fonte, int concluidoPct) {
  HeroAcoes a = {0};
  if (!visivel || !item) return a;
  a.verTitulo = 1;
  if (!optIn || !item->imdb[0]) return a;

  // Um episodio concluido depende da resolucao do proximo pelo player.
  // Nao oferecer retomada do episodio antigo nem inventar um alvo para a serie.
  int emCurso = item->progresso > 0 && item->progresso < concluidoPct;
  int filme = !strcmp(item->tipo, "movie");
  int episodio = !strcmp(item->tipo, "series") && item->episodio > 0 &&
                 item->temporada >= 0 && item->progresso < concluidoPct;
  if (filme || episodio) a.reproducao = emCurso ? HERO_CONTINUAR : HERO_ASSISTIR;

  if (fonte >= AJ_SALVOS_LOCAL && fonte <= AJ_SALVOS_SIMKL)
    a.biblioteca = cat_imdb_na_lista_na_fonte(item->imdb, fonte) ? HERO_SALVO : HERO_SALVAR;
  return a;
}

#endif
