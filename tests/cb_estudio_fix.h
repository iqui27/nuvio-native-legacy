// Titulos do estudio ou do canal (CF-20, CF-21, CS-09, CS-10): a pagina do
// TMDB das pranchas, no lugar da rede. O resto (rota de Detalhes, vertudo,
// foco, cartazes) e o do app. Ligar com -Wl,--wrap das funcoes abaixo.
#ifndef CB_ESTUDIO_FIX_H
#define CB_ESTUDIO_FIX_H
#include "descoberta.h"
typedef struct { const char *titulo, *arq; int ano, nota; } FxTit;
typedef struct { long id; int total, n, fim, prog; const FxTit *t; } FxEst;
static const FxTit FX_ALCON[] = {
  { "Blade Runner 2049", "estudio-poster-335984-blade-runner-2049.jpg", 2017, 76 }, { "Da Magia à Sedução: Feitiço de Amor", "estudio-poster-1302904-da-magia-a-seducao-feitico-de-amor.jpg", 2026, 71 },
  { "O Outro Lado das Redes", "estudio-poster-1281331-o-outro-lado-das-redes.jpg", 2026, 67 }, { "Os Suspeitos", "estudio-poster-146233-os-suspeitos.jpg", 2013, 81 },
  { "Garfield - Fora de Casa", "estudio-poster-748783-garfield-fora-de-casa.jpg", 2024, 69 }, { "O Livro de Eli", "estudio-poster-20504-o-livro-de-eli.jpg", 2010, 68 },
  { "Um Sonho Possível", "estudio-poster-22881-um-sonho-possivel.jpg", 2009, 77 }, { "Insônia", "estudio-poster-320-insonia.jpg", 2002, 70 },
  { "Transcendence: A Revolução", "estudio-poster-157353-transcendence-a-revolucao.jpg", 2014, 61 }, { "Caçadores de Emoção: Além do Limite", "estudio-poster-257088-cacadores-de-emocao-alem-do-limite.jpg", 2015, 59 },
  { "12 Heróis", "estudio-poster-429351-12-herois.jpg", 2018, 64 }, { "16 Quadras", "estudio-poster-2207-16-quadras.jpg", 2006, 65 } };
static const FxTit FX_SCOTT[] = {
  { "Blade Runner 2049", "estudio-poster-335984-blade-runner-2049.jpg", 2017, 76 }, { "Gladiador", "estudio-poster-98-gladiador.jpg", 2000, 82 },
  { "Cruzada", "estudio-poster-1495-cruzada.jpg", 2005, 71 }, { "Falcão Negro em Perigo", "estudio-poster-855-falcao-negro-em-perigo.jpg", 2001, 74 },
  { "Déjà Vu", "estudio-poster-7551-deja-vu.jpg", 2006, 69 }, { "Chamas da Vingança", "estudio-poster-9509-chamas-da-vinganca.jpg", 2004, 75 },
  { "Thelma & Louise", "estudio-poster-1541-thelma-louise.jpg", 1991, 76 }, { "A Noite das Bruxas", "estudio-poster-945729-a-noite-das-bruxas.jpg", 2023, 66 },
  { "Esquadrão Classe A", "estudio-poster-34544-esquadrao-classe-a.jpg", 2010, 64 }, { "Inimigo do Estado", "estudio-poster-9798-inimigo-do-estado.jpg", 1998, 71 },
  { "A Perseguição", "estudio-poster-75174-a-perseguicao.jpg", 2012, 66 }, { "O Assassinato de Jesse James pelo Covarde Robert Ford", "estudio-poster-4512-o-assassinato-de-jesse-james-pelo-covard.jpg", 2007, 71 } };
static const FxTit FX_APPLE[] = {
  { "Cabo do Medo", "rede-poster-277439-cabo-do-medo.jpg", 2026, 71 }, { "Slow Horses", "rede-poster-95480-slow-horses.jpg", 2022, 81 }, { "Silo", "rede-poster-125988-silo.jpg", 2023, 82 },
  { "Bad Monkey", "rede-poster-130853-bad-monkey.jpg", 2024, 72 }, { "Ted Lasso", "rede-poster-97546-ted-lasso.jpg", 2020, 84 }, { "For All Mankind", "rede-poster-87917-for-all-mankind.jpg", 2019, 77 },
  { "Ruptura", "rede-poster-95396-ruptura.jpg", 2022, 84 }, { "Noturno", "rede-poster-292741-noturno.jpg", 2026, 76 }, { "The Morning Show", "rede-poster-90282-the-morning-show.jpg", 2019, 77 },
  { "Fundação", "rede-poster-93740-fundacao.jpg", 2021, 77 }, { "12 12 12", "rede-poster-254630-12-12-12.jpg", 2026, 60 }, { "Stick", "rede-poster-248830-stick.jpg", 2025, 74 } };
static const FxTit FX_RED[] = {
  { "Ruptura", "estudio-poster-95396-ruptura.jpg", 2022, 84 }, { "No Escuro", "estudio-poster-85727-no-escuro.jpg", 2019, 77 }, { "Another Period", "estudio-poster-62819-another-period.jpg", 2015, 68 },
  { "Burning Love", "estudio-poster-44189-burning-love.jpg", 2012, 74 }, { "20 to 1", "", 2005, 27 }, { "Deserto Selvagem", "estudio-poster-116793-deserto-selvagem.jpg", 2023, 66 },
  { "Escape at Dannemora", "estudio-poster-72039-escape-at-dannemora.jpg", 2018, 75 }, { "The Birthday Boys", "estudio-poster-57753-the-birthday-boys.jpg", 2013, 69 },
  { "Big Time In Hollywood", "estudio-poster-62445-big-time-in-hollywood.jpg", 2015, 70 }, { "Protective Custody", "", 0, 0 },
  { "The Meltdown with Jonah and Kumail", "estudio-poster-63079-the-meltdown-with-jonah-and-kumail.jpg", 2014, 64 }, { "Born to Bowl", "estudio-poster-314922-born-to-bowl.jpg", 2026, 74 } };
static FxEst fxEst[] = { { 0, 46, 20, 0, 56, FX_ALCON }, { 0, 136, 20, 0, 56, FX_SCOTT }, { 2552, 219, 20, 0, 0, FX_APPLE }, { 0, 14, 14, 1, 0, FX_RED } };
static const FxEst *fxAtual;
static int fxChave;   // so a grade precisa da chave: a pagina roda sem rede
const char *__real_desc_chave_tmdb(void);
const char *__wrap_desc_chave_tmdb(void) { return fxChave ? "chave-sintetica" : __real_desc_chave_tmdb(); }
static unsigned fxRev = 1;
static const FxEst *fxPorId(long id) { for (int i = 0; i < 4; i++) if (fxEst[i].id == id) return &fxEst[i]; return NULL; }
void __wrap_desc_vertudo_fonte_desde(const ColSource *s, int pagina) { (void)pagina; fxAtual = fxPorId(s->tmdbId); fxRev++; }
int __wrap_desc_vertudo_n(void) { return fxAtual ? fxAtual->n : 0; }
int __wrap_desc_vertudo_n_bruto(void) { return fxAtual ? fxAtual->n : 0; }
int __wrap_desc_vertudo_item(int i, CatItem *d) {
  const FxTit *t;
  if (!fxAtual || i < 0 || i >= fxAtual->n) return 0;
  t = &fxAtual->t[i % 12];   // alem da dobra repetem: a prancha so desenha doze
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "tmdb:%ld%02d", fxAtual->id, i); strcpy(d->tipo, ehSerie() ? "series" : "movie");
  snprintf(d->titulo, sizeof d->titulo, "%s", t->titulo); d->nota = t->nota;
  if (t->ano) snprintf(d->meta, sizeof d->meta, "%d", t->ano);
  if (t->arq[0]) arq(d->poster, sizeof d->poster, t->arq);
  if (i == 0) d->progresso = fxAtual->prog;
  return 1;
}
int __wrap_desc_vertudo_item_bruto(int i, CatItem *d) { return __wrap_desc_vertudo_item(i, d); }
int __wrap_desc_vertudo_erro(void) { return 0; }
int __wrap_desc_vertudo_carregando(void) { return 0; }
int __wrap_desc_vertudo_fim(void) { return !fxAtual || fxAtual->fim; }
int __wrap_desc_vertudo_pagina(void) { return 1; }
int __wrap_desc_vertudo_servidor_total(void) { return fxAtual ? fxAtual->total : 0; }
unsigned __wrap_desc_vertudo_revisao(void) { return fxRev; }
void __wrap_desc_vertudo_mais(void) {}
int __wrap_desc_estudio_total(long id, int rede, int serie) { const FxEst *e = fxPorId(id); (void)rede; (void)serie; return e ? e->total : 0; }
#endif
