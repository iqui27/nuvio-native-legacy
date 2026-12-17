// Teto e paginacao das listas do Trakt (#6 Shield: biblioteca com 213 de 1600+).
// Sem rede: o Trakt falso pagina a watchlist por ?page=&limit= (cada pagina
// capada em PAG_SERVIDOR, como o servidor pode fazer) e responde a colecao inteira de
// uma vez. Compilado com e sem -DNV_ANDROID (os tetos sao os mesmos nas duas).
#include <assert.h>
#include "nvtmp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "stub_perfisessao.h"
#include "../src/trakt.c"
#ifndef TRAKT_LISTA_MAX   /* codigo antigo (prova de que o teste falha antes) */
#define TRAKT_LISTA_MAX 400
#define SEM_CRESC 1
#endif

static int falhas, nPedidos, nPaginasWl;
#define PAG_SERVIDOR 150
static int filmesWl = 1100, seriesWl = 500, filmesCol = 600;
static int paginaServidor = PAG_SERVIDOR, paginaSemImdb, failedPage;
static void verifica(int ok, const char *caso) {
  if (!ok) { fprintf(stderr, "FAIL: %s\n", caso); falhas++; }
}

static unsigned long long geracaoCatalogo = 1;
static int envelheceNaPagina;  // pagina em que a geracao vira (0 = nunca)
unsigned long long cat_historico_geracao(void) { return geracaoCatalogo; }
void cat_historico_definir_id(const char *i, const char *t, int v) { (void)i; (void)t; (void)v; }
int cat_historico_definir_se_geracao(const char *i, const char *t, int v, unsigned long long g) {
  (void)i; (void)t; (void)v; (void)g; return 1;
}

static char *itens(int inicio, int qtd, int serie) {
  size_t cap = (size_t)qtd * 120 + 8, u = 0;
  char *s = malloc(cap);
  int i;
  assert(s);
  s[u++] = '[';
  for (i = 0; i < qtd; i++)
    u += (size_t)snprintf(s + u, cap - u,
      "%s{\"listed_at\":\"x\",\"%s\":{\"title\":\"T%d\",\"ids\":{\"imdb\":\"tt%07d\"}}}",
      i ? "," : "", serie ? "show" : "movie", inicio + i, (serie ? 5000000 : 0) + inicio + i);
  snprintf(s + u, cap - u, "]");
  return s;
}
char *rede_baixar_com(const char *url, int segundos, const char *const *cab) {
  int serie = strstr(url, "/shows") != NULL, total, p = 1, lim = 0, ini, q;
  const char *pg = strchr(url, '?');
  (void)segundos; (void)cab;
  nPedidos++;
  if (strstr(url, "/sync/collection/")) return itens(0, serie ? 0 : filmesCol, serie);
  assert(strstr(url, "/sync/watchlist/"));
  assert(strstr(url, "/added/desc"));   // #610: newest first
  total = serie ? seriesWl : filmesWl;
  // SEM page/limit o servidor falso entrega so 250 (um Trakt que trunca a
  // resposta sem paginar e exatamente o sintoma do Shield: 213 de 1600+).
  if (!pg) return itens(0, total < 250 ? total : 250, serie);
  assert(sscanf(pg, "?page=%d&limit=%d", &p, &lim) == 2 && p > 0 && lim > 0);
  if (p == failedPage) return NULL;
  if (p == envelheceNaPagina) geracaoCatalogo++;   // perfil/mapa virou no meio da leitura
  if (lim > paginaServidor) lim = paginaServidor;
  if (!serie && p == paginaSemImdb) return strdup("[{\"movie\":{\"title\":\"No IMDb\",\"ids\":{\"trakt\":123}}}]");
  nPaginasWl++;
  ini = (p - 1) * lim;
  q = ini < total ? total - ini : 0;
  if (q > lim) q = lim;
  return itens(ini, q, serie);
}

char *rede_baixar_st_retry(const char *url, int seconds, const char *const *headers, int *status, int *retry) {
  char *body = rede_baixar_com(url, seconds, headers);
  *status = body ? 200 : 0; *retry = 0; return body;
}
int rede_pedir(const RedePedido *request, RedeResposta *response) {
  (void)request; response->erro = REDE_INDISPONIVEL; return 0;
}
void rede_resposta_limpar(RedeResposta *response) { free(response->corpo); free(response->cabecalhos); }
const char *i18n(const char *s) { return s; }

// Captura o que trakt_lista imprime em stdout.
static char logbuf[4096];
static int salvo = -1;
static char caminho[256];
static void captura(int liga) {
  fflush(stdout);
  if (liga) {
    int fd;
    snprintf(caminho, sizeof caminho, "%s/biblimites-log.%d", nvt_dir(), (int)getpid());
    fd = open(caminho, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    salvo = dup(1);
    dup2(fd, 1); close(fd);
  } else {
    FILE *f;
    size_t n;
    dup2(salvo, 1); close(salvo);
    f = fopen(caminho, "r");
    n = f ? fread(logbuf, 1, sizeof logbuf - 1, f) : 0;
    logbuf[n] = 0;
    if (f) fclose(f);
    unlink(caminho);
  }
}

int main(void) {
  CatItem *v;
  int n, i, rep = 0;
  ligado = 1;
  snprintf(token, sizeof token, "t"); snprintf(cliente, sizeof cliente, "c");
  verifica(TRAKT_LISTA_MAX == 400, "TRAKT_LISTA_MAX == 400 (igual TV e Android)");

  // 1600 na conta, servidor devolve 150 por pagina: precisa de varias paginas
  // e guardar exatamente o teto (400); o resto fica de fora, com aviso.
  captura(1);
  v = malloc(sizeof(CatItem) * (size_t)TRAKT_LISTA_MAX);
  n = trakt_lista("watchlist", v, TRAKT_LISTA_MAX);
  captura(0);
  verifica(n == TRAKT_LISTA_MAX, "watchlist: guarda exatamente o teto");
  verifica(nPaginasWl > 1, "watchlist: mais de uma pagina pedida");
  verifica(nPaginasWl <= 5, "watchlist: nao pede alem do teto");
  verifica(strstr(logbuf, "watchlist: 400 de ") != NULL && strstr(logbuf, "(paginas ") != NULL,
           "log N de M (paginas X)");
  verifica(strstr(logbuf, "teto 400 da plataforma; ") != NULL &&
           strstr(logbuf, " ficaram de fora") != NULL, "log do teto e dos que ficaram de fora");
  for (i = 1; i < n; i++) if (!strcmp(v[i].imdb, v[i-1].imdb)) rep++;
  verifica(!rep && !strcmp(v[0].imdb, "tt0000000") && !strcmp(v[399].imdb, "tt0000399") &&
           !strcmp(v[399].tipo, "movie"), "sem duplicata, na ordem, filmes antes de series");
  free(v);
#ifndef SEM_CRESC
  { CatItem *w = NULL;
    int m = trakt_lista_cresc("watchlist", &w, TRAKT_LISTA_MAX);
    verifica(m == TRAKT_LISTA_MAX && w && !strcmp(w[0].imdb, "tt0000000") &&
             !strcmp(w[399].imdb, "tt0000399"), "variante crescente igual a fixa");
    free(w); }
#endif

  // Conta que cabe no teto: paginas ate esgotar, tudo guardado, sem aviso.
  filmesWl = 200; seriesWl = 100; nPaginasWl = 0;
  captura(1);
  v = malloc(sizeof(CatItem) * (size_t)TRAKT_LISTA_MAX);
  n = trakt_lista("watchlist", v, TRAKT_LISTA_MAX);
  captura(0);
  verifica(n == 300 && nPaginasWl > 2, "conta menor que o teto: tudo, varias paginas");
  verifica(!strstr(logbuf, "ficaram de fora"), "sem aviso de teto quando cabe");
  verifica(!strcmp(v[200].tipo, "series"), "series depois dos filmes");
  free(v);

  nPedidos = 0;
  captura(1);
  v = malloc(sizeof(CatItem) * (size_t)TRAKT_LISTA_MAX);
  n = trakt_lista("collection", v, TRAKT_LISTA_MAX);
  captura(0);
  verifica(n == (filmesCol < TRAKT_LISTA_MAX ? filmesCol : TRAKT_LISTA_MAX), "colecao");
  verifica(nPedidos == 2, "colecao nao pagina: um pedido por tipo");
  verifica(v[0].naColecao && !v[0].naLista, "marca de colecao");
  free(v);

  // #639: a geracao virando NO MEIO da leitura nao pode devolver uma lista
  // valida (vazia ou parcial) — era o que esvaziava a fileira da watchlist
  // ate a proxima leitura boa ("titulos somem e voltam sozinhos"). Tem de
  // sair como falha, e o chamador fica com a copia guardada da sessao.
  { CatItem *w = NULL; int m;
    filmesWl = 200; seriesWl = 100; paginaServidor = PAG_SERVIDOR;
    envelheceNaPagina = 2; geracaoCatalogo = 1;
    m = trakt_lista_cresc("watchlist", &w, TRAKT_LISTA_MAX);
    verifica(m < 0, "geracao velha no meio da leitura: falha, nao lista vazia/parcial");
    free(w); w = NULL;
    envelheceNaPagina = 0; geracaoCatalogo = 1;
    m = trakt_lista_cresc("watchlist", &w, TRAKT_LISTA_MAX);
    verifica(m == 300, "geracao estavel: leitura completa de novo");
    free(w); }

  if (!falhas)
#ifdef NV_ANDROID
    puts("biblimites trakt (android): PASS");
#else
    puts("biblimites trakt (tv): PASS");
#endif
  return falhas ? 1 : 0;
}
