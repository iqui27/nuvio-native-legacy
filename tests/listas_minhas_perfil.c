// Focused regression for PR #1008: lst_n_fonte(LST_TRAKT) fallback to nMinhas
// must not leak Trakt personal lists across profile/session switches, and
// stale in-flight lst_minhas_pedir() completions must be discarded.
#include "listas.h"
#include "addons.h"
#include "caca.h"
#include "colecoes.h"
#include "dados.h"
#include "descoberta.h"
#include "extras.h"
#include "fileiras.h"
#include "idioma.h"
#include "musica.h"
#include "nuvem.h"
#include "perfis.h"
#include "recomenda.h"
#include "rede.h"
#include "servidores.h"
#include "simkl.h"
#include "simklauth.h"
#include "trakt.h"
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t sessaoTrava = PTHREAD_MUTEX_INITIALIZER;
static int perfilAtual = 1;
static uint64_t sessaoAtual = 1;

static pthread_mutex_t fetchTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fetchCond = PTHREAD_COND_INITIALIZER;
static int mockTraktAuth;
static int mockBlockFetch;
static int fetchEntered;
static int releaseFetch;
static int fetchReturned;

static void switchProfile(int perfil) {
  pthread_mutex_lock(&sessaoTrava);
  perfilAtual = perfil;
  sessaoAtual++;
  pthread_mutex_unlock(&sessaoTrava);
}

int perfis_ativo(void) {
  int p;
  pthread_mutex_lock(&sessaoTrava);
  p = perfilAtual;
  pthread_mutex_unlock(&sessaoTrava);
  return p;
}

uint64_t perfis_sessao_geracao(void) {
  uint64_t g;
  pthread_mutex_lock(&sessaoTrava);
  g = sessaoAtual;
  pthread_mutex_unlock(&sessaoTrava);
  return g;
}

int perfis_sessao_atual(uint64_t geracao) {
  return geracao == perfis_sessao_geracao();
}

int perfis_sessao_travar(uint64_t geracao) {
  pthread_mutex_lock(&sessaoTrava);
  if (geracao == sessaoAtual) return 1;
  pthread_mutex_unlock(&sessaoTrava);
  return 0;
}

void perfis_sessao_destravar(void) {
  pthread_mutex_unlock(&sessaoTrava);
}

// ---- minimal stubs for symbols referenced by src/listas.c
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo; return 1;
}
int dados_apagar(const char *nome) { (void)nome; return 0; }
int col_extra_definir(const ColFolder *v, int n) { (void)v; (void)n; return 0; }
int col_definir_json(const char *json) { (void)json; return 0; }
int col_n(void) { return 0; }
const ColFolder *col_folder(int i) { (void)i; return NULL; }
void col_chave_grupo(const char *g, char *d, unsigned n) {
  (void)g; if (d && n) d[0] = 0;
}
int fil_estado_chave(const char *c) { (void)c; return -1; }
void fil_registrar(const char *c, const char *t, const char *b, const char *g, int a) {
  (void)c; (void)t; (void)b; (void)g; (void)a;
}
void fil_gravar_registro(void) {}
int fil_n(void) { return 0; }
const char *fil_chave(int i) { (void)i; return ""; }
int fil_estado(int i) { (void)i; return -1; }
int fil_adicionar(int i, int *s) { (void)i; if (s) *s = 0; return 0; }
int fil_remover(int i) { (void)i; return 0; }
const char *recomenda_identidade_trakt(void) { return ""; }
void desc_repetir_silencioso(void) {}
void desc_vertudo_fonte(const ColSource *s) { (void)s; }
void desc_vertudo_filtro(const char *b, const char *t, const char *i, const char *g) {
  (void)b; (void)t; (void)i; (void)g;
}
int desc_vertudo_n_bruto(void) { return 0; }
int desc_vertudo_item_bruto(int i, CatItem *o) { (void)i; (void)o; return 0; }
int desc_vertudo_carregando(void) { return 0; }
int desc_vertudo_erro(void) { return 0; }
int desc_vertudo_extra(int r, DescItemLista *o) { (void)r; (void)o; return 0; }
void desc_vertudo_mais(void) {}
const char *nuvem_trakt_cliente(void) { return ""; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
int extras_mdblist_tem_chave(void) { return 0; }
int extras_mdblist_chave(char *dst, unsigned n) { if (dst && n) dst[0] = 0; return 0; }
const char *simklauth_token(void) { return ""; }
char *simkl_lista_corpo(const char *t, const char *e) { (void)t; (void)e; return NULL; }
int caca_n_trilhas(void) { return 0; }
int caca_trilha(int i, CacaTrilha *t) { (void)i; (void)t; return 0; }
void caca_previa_lista(int tipo, long alvo, const char *lista, const char *nome, const char *foto) {
  (void)tipo; (void)alvo; (void)lista; (void)nome; (void)foto;
}
int caca_n_filmes(int s) { (void)s; return 0; }
int caca_filme(int s, int i, CacaFilme *f) { (void)s; (void)i; (void)f; return 0; }
int caca_info(int s, CacaInfo *c) { (void)s; (void)c; return 0; }
int servidores_pagina(const char *k, int in, int lim, CatItem *o, int m, int *t, int *r) {
  (void)k; (void)in; (void)lim; (void)o; (void)m; if (t) *t = 0; if (r) *r = 0; return 0;
}
int mus_listar(MusSalva *out, int max) { (void)out; (void)max; return 0; }
const char *i18n(const char *s) { return s; }
int trakt_enfeitar_lote(CatItem *saida, int n) { (void)saida; (void)n; return 0; }
int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t sessao) {
  (void)saida; (void)n; (void)sessao; return 0;
}
char *rede_baixar_st_retry(const char *url, int segundos,
                            const char *const *cab, int *st, int *ra) {
  (void)url; (void)segundos; (void)cab; if (st) *st = 0; if (ra) *ra = 0; return NULL;
}

int trakt_cabecalhos(const char **cab, char *aut, size_t nAut,
                     char *chave, size_t nChave) {
  int auth;
  pthread_mutex_lock(&fetchTrava);
  auth = mockTraktAuth;
  pthread_mutex_unlock(&fetchTrava);
  if (!auth) {
    if (aut && nAut) aut[0] = 0;
    if (chave && nChave) chave[0] = 0;
    return 0;
  }
  snprintf(aut, nAut, "Authorization: Bearer token-perfil-a");
  snprintf(chave, nChave, "trakt-api-key: chave-teste");
  cab[0] = aut;
  cab[1] = "trakt-api-version: 2";
  cab[2] = chave;
  cab[3] = NULL;
  return 1;
}

static int waitFlag(int *flag) {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  ts.tv_sec += 5;
  pthread_mutex_lock(&fetchTrava);
  while (!*flag) {
    if (pthread_cond_timedwait(&fetchCond, &fetchTrava, &ts) == ETIMEDOUT && !*flag) {
      pthread_mutex_unlock(&fetchTrava);
      return 0;
    }
  }
  pthread_mutex_unlock(&fetchTrava);
  return 1;
}

char *rede_baixar_com(const char *url, int segundos, const char *const *cab) {
  (void)segundos;
  if (!url || strcmp(url, "https://api.trakt.tv/users/me/lists") != 0) return NULL;
  if (!cab || !cab[0] || strncmp(cab[0], "Authorization: Bearer ", 22) != 0) return NULL;
  pthread_mutex_lock(&fetchTrava);
  if (mockBlockFetch) {
    fetchEntered = 1;
    pthread_cond_broadcast(&fetchCond);
    while (!releaseFetch) {
      pthread_cond_wait(&fetchCond, &fetchTrava);
    }
  }
  pthread_mutex_unlock(&fetchTrava);

  char *resp = strdup("[{\"name\":\"Atrasada\",\"ids\":{\"trakt\":910,\"slug\":\"atrasada\"}},"
                      "{\"name\":\"Atrasada 2\",\"ids\":{\"trakt\":911,\"slug\":\"atrasada-2\"}}]");
  pthread_mutex_lock(&fetchTrava);
  fetchReturned = 1;
  pthread_cond_broadcast(&fetchCond);
  pthread_mutex_unlock(&fetchTrava);
  return resp;
}

#define CHECK(cond, ...) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL: "); \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, "\n"); \
    return 1; \
  } \
} while (0)

int main(void) {
  LstLista l;

  // 1. Profile A with nMinhas > 0 -> Profile B via lst_abrir_sessao()
  switchProfile(1);
  lst_minhas_teste("[{\"name\":\"Noites\",\"ids\":{\"trakt\":901,\"slug\":\"noites\"},\"item_count\":3},"
                   "{\"name\":\"Cult\",\"ids\":{\"trakt\":902,\"slug\":\"cult\"},\"item_count\":5}]");
  CHECK(lst_minhas_n() == 2, "perfil A: lst_minhas_n() == %d (esperado 2)", lst_minhas_n());
  CHECK(lst_n_fonte(LST_TRAKT) == 2, "perfil A: lst_n_fonte(LST_TRAKT) == %d (esperado 2)", lst_n_fonte(LST_TRAKT));
  CHECK(lst_minha(0, &l) && l.traktId == 901 && !strcmp(l.titulo, "Noites"),
        "perfil A: lst_minha(0) confere");

  switchProfile(2);
  lst_abrir_sessao();
  CHECK(lst_n_fonte(LST_TRAKT) == 0,
        "[caso 1] apos troca para perfil B via lst_abrir_sessao(), lst_n_fonte(LST_TRAKT) == %d (esperado 0)",
        lst_n_fonte(LST_TRAKT));
  CHECK(lst_minhas_n() == 0, "[caso 1] lst_minhas_n() == %d (esperado 0)", lst_minhas_n());
  CHECK(!lst_minha(0, &l), "[caso 1] lst_minha(0) nao devolve lista do perfil A");
  CHECK(!lst_minhas_carregando(), "[caso 1] lst_minhas_carregando() == 0");

  // 2. Direct lst_esquecer() and lst_esquecer_conta()
  lst_minhas_teste("[{\"name\":\"Conta\",\"ids\":{\"trakt\":903,\"slug\":\"conta\"}}]");
  CHECK(lst_n_fonte(LST_TRAKT) == 1, "[caso 2a] pre-esquecer n == 1");
  lst_esquecer();
  CHECK(lst_n_fonte(LST_TRAKT) == 0 && lst_minhas_n() == 0 && !lst_minha(0, &l),
        "[caso 2a] lst_esquecer() limpa nMinhas e minhas[] (lst_n_fonte=%d, lst_minhas_n=%d)",
        lst_n_fonte(LST_TRAKT), lst_minhas_n());

  lst_minhas_teste("[{\"name\":\"Logout\",\"ids\":{\"trakt\":904,\"slug\":\"logout\"}}]");
  CHECK(lst_n_fonte(LST_TRAKT) == 1, "[caso 2b] pre-logout n == 1");
  lst_esquecer_conta();
  CHECK(lst_n_fonte(LST_TRAKT) == 0 && lst_minhas_n() == 0 && !lst_minha(0, &l),
        "[caso 2b] lst_esquecer_conta() limpa nMinhas e minhas[]");

  // 3. Same-profile fallback preserved when tabs[LST_TAB_TRAKT].n == 0
  lst_minhas_teste("[{\"name\":\"Pessoal B1\",\"ids\":{\"trakt\":905,\"slug\":\"pb1\"}},"
                   "{\"name\":\"Pessoal B2\",\"ids\":{\"trakt\":906,\"slug\":\"pb2\"}}]");
  CHECK(lst_n_fonte(LST_TRAKT) == 2, "[caso 3] mesmo perfil usa nMinhas quando tab vazia");
  CHECK(lst_ler_trakt("[{\"name\":\"Tab\",\"ids\":{\"trakt\":907,\"slug\":\"tab\"}}]", 0) == 1,
        "[caso 3] lst_ler_trakt carrega tab");
  CHECK(lst_n_fonte(LST_TRAKT) == 1, "[caso 3] tab preenchida tem prioridade sobre nMinhas");
  lst_invalidar_trakt();
  CHECK(lst_n_fonte(LST_TRAKT) == 2, "[caso 3] lst_invalidar_trakt preserva fallback nMinhas no mesmo perfil");
  lst_abrir_sessao();
  CHECK(lst_n_fonte(LST_TRAKT) == 0, "[caso 3] lst_abrir_sessao zera nMinhas");

  // 4. Stale in-flight lst_minhas_pedir() racing with profile switch
  switchProfile(1);
  lst_abrir_sessao();
  pthread_mutex_lock(&fetchTrava);
  mockTraktAuth = 1;
  mockBlockFetch = 1;
  fetchEntered = 0;
  releaseFetch = 0;
  fetchReturned = 0;
  pthread_mutex_unlock(&fetchTrava);

  lst_minhas_pedir();
  CHECK(waitFlag(&fetchEntered), "[caso 4] worker entrou no fetch");

  switchProfile(2);
  lst_abrir_sessao();
  CHECK(lst_n_fonte(LST_TRAKT) == 0 && lst_minhas_n() == 0 && !lst_minhas_carregando(),
        "[caso 4] troca de perfil zera estado antes da resposta atrasada");

  pthread_mutex_lock(&fetchTrava);
  mockTraktAuth = 0;
  releaseFetch = 1;
  pthread_cond_broadcast(&fetchCond);
  pthread_mutex_unlock(&fetchTrava);
  CHECK(waitFlag(&fetchReturned), "[caso 4] fetch atrasado retornou");

  {
    struct timespec z = { 0, 50000000L };
    nanosleep(&z, NULL);
  }
  CHECK(lst_n_fonte(LST_TRAKT) == 0 && lst_minhas_n() == 0 && !lst_minha(0, &l) && !lst_minhas_carregando(),
        "[caso 4] resposta atrasada do perfil A foi descartada apos troca (lst_n_fonte=%d, lst_minhas_n=%d)",
        lst_n_fonte(LST_TRAKT), lst_minhas_n());

  puts("listas_minhas_perfil: PASS");
  return 0;
}
