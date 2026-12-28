// detail_credito_episodio() e episodioPadrao() REAIS de src/detail.c, com a
// reassistida real de src/rewatch.c: em que episodio o Continuar/Rever da ficha
// da pessoa comeca uma serie (PR 1413).
#include "catalogo.h"
#include "rewatch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static CatItem it;
static CatEp eps[3];
static int nEps, idx, aberto = 1, saindo, pessoaAberta, detEpAlvoT, detEpAlvoE;
static int trakt, carregando, histPronto, proxT, proxE;
int perfis_ativo(void) { return 1; }
int sessao_logada(void) { return 0; }
const char *sessao_usuario(void) { return ""; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *s) { (void)n; (void)s; return 1; }
int dados_apagar(const char *n) { (void)n; return 1; }
const CatItem *cat_item(int i) { (void)i; return &it; }
const CatEp *cat_episodio(int i, int e) { (void)i; return e < nEps ? eps + e : NULL; }
const CatEp *cat_episodios(int i, int *n) { (void)i; *n = nEps; return eps; }
int cat_n_episodios(int i) { (void)i; return nEps; }
int cat_episodio_fixado_item(int i, int *t, int *e, char *n, size_t c) { (void)i; (void)t; (void)e; (void)n; (void)c; return 0; }
static int jfid_e(const char *s) { (void)s; return 0; }
static int ajustes_cw_concluido(void) { return 90; }
static int extras_ep_visto(int t, int e) { (void)t; (void)e; return 0; }
static int marcaT, marcaE;   // o proximo pelas marcas desta TV
static int vistoep_primeiro_nao_visto(const char *s, int *t, int *e) { (void)s; (void)t; (void)e; return 0; }
static int proximoDosVistos(const CatItem *c, int *t, int *e) { (void)c; if (!marcaE) return 0; *t = marcaT; *e = marcaE; return 1; }
static int extras_proximo_episodio(int *t, int *e) { if (!histPronto || !proxE) return 0; *t = proxT; *e = proxE; return 1; }
static int extras_progresso_pronto(void) { return histPronto; }
static int extras_carregando(void) { return carregando; }
static int extras_n_temporadas(void) { return 0; }
static int extras_temporada_numero(int t) { return t; }
static int extras_n_eps(int t) { (void)t; return 0; }
static int extras_ep_numero(int t, int i) { (void)t; return i; }
static int trakt_ativo(void) { return trakt; }
static const CatEp *primeiroEpRegular(void) { return nEps ? eps : NULL; }
#include "ep.inc"
int main(void) {
  int t = 0, e = 0;
  strcpy(it.imdb, "tt123"); strcpy(it.tipo, "series");
  assert(!detail_credito_episodio(&t, &e));                         // sem lista
  nEps = 3;
  eps[0].temporada = 1; eps[0].episodio = 1;
  eps[1].temporada = 1; eps[1].episodio = 2;
  eps[2].temporada = 3; eps[2].episodio = 5;
  trakt = carregando = 1;
  assert(!detail_credito_episodio(&t, &e));                         // lista antes do historico: nao e T1E1
  marcaT = 1; marcaE = 2;
  assert(!detail_credito_episodio(&t, &e));                         // marcas desta TV: so parte do historico
  carregando = 0;
  assert(detail_credito_episodio(&t, &e) == 2 && t == 1 && e == 2); // o Trakt falhou: vale o que ha
  carregando = 1;
  histPronto = 1; proxT = 3; proxE = 5;
  assert(detail_credito_episodio(&t, &e) == 2 && t == 3 && e == 5);
  marcaE = 0;
  proxE = 0;
  assert(detail_credito_episodio(&t, &e) == 1 && t == 1 && e == 1); // tudo visto: Rever do primeiro
  assert(rewatch_iniciar("tt123", RW_ORIGEM_TITULO));
  assert(detail_credito_episodio(&t, &e) == 1 && t == 1 && e == 1); // nada revisto ainda: e so o primeiro da lista
  rewatch_registrar("tt123", 1, 1);
  histPronto = 0;
  assert(detail_credito_episodio(&t, &e) == 2 && t == 1 && e == 2); // reassistida nao espera o Trakt
  histPronto = 1;
  it.temporada = 3; it.episodio = 5; it.progresso = 40;
  assert(detail_credito_episodio(&t, &e) == 2 && t == 1 && e == 2); // a reassistida manda
  rewatch_registrar("tt123", 1, 2); rewatch_registrar("tt123", 3, 5);
  assert(!detail_credito_episodio(&t, &e));                         // reassistida completa
  rewatch_encerrar("tt123");
  assert(detail_credito_episodio(&t, &e) == 2 && t == 3 && e == 5); // parado no meio
  pessoaAberta = 1; assert(detail_credito_episodio(&t, &e) == -1);
  pessoaAberta = 0; saindo = 1; assert(detail_credito_episodio(&t, &e) == -1);
  puts("creditotoca (episodio): ok");
  return 0;
}
