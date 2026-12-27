// Ver parceria.h.
#include "parceria.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ELENCO_POR_TITULO 18   // depois disso sao pontas, nao parceria
#define GENTE 420
#define DENOVO_MS 30000u
typedef struct { long pessoa; int ger, n; long tmdb[PAR_TITS]; unsigned char tv[PAR_TITS]; } Pedido;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Parceiro lista[PAR_MAX];
static int quantos, geracao;
static long atual;
static Uint32 denovoEm;   // nenhum titulo respondeu: quando a mesma pessoa pode pedir outra vez (0 = nao precisa)

static void marcarFalha(int ger) {   // com a trava na mao
  if (ger == geracao && !(denovoEm = SDL_GetTicks() + DENOVO_MS)) denovoEm = 1;
}
static void *fio(void *arg) {
  Pedido *q = arg;
  const char *k = desc_chave_tmdb_reserva();
  Parceiro *g = calloc(GENTE, sizeof *g);
  int ng = 0, out = 0, respostas = 0;
  for (int t = 0; g && k && k[0] && t < q->n; t++) {
    char api[256], *resp;
    const char *p;
    int vez = 0;
    pthread_mutex_lock(&trava); vez = q->ger != geracao; pthread_mutex_unlock(&trava);
    if (vez) break;   // ja e outra pessoa
    snprintf(api, sizeof api, "https://api.themoviedb.org/3/%s/%ld/%s?api_key=%s", q->tv[t] ? "tv" : "movie", q->tmdb[t], q->tv[t] ? "aggregate_credits" : "credits", k);
    if (!(resp = rede_baixar(api, 8))) continue;
    respostas++;
    for (p = js_array(resp, NULL, "cast"); p && vez < ELENCO_POR_TITULO; p = js_prox(js_fim(p)), vez++) {
      const char *f = js_fim(p);
      long id = (long)js_num(p, f, "id", 0.0);
      char foto[96] = "";
      int i = 0;
      if (!id || id == q->pessoa) continue;
      while (i < ng && g[i].id != id) i++;
      if (i == ng) {
        if (ng == GENTE) continue;
        g[ng].id = id;
        js_texto(p, f, "name", g[ng].nome, sizeof g[ng].nome);
        js_texto(p, f, "profile_path", foto, sizeof foto);
        if (foto[0] == '/') snprintf(g[ng].foto, sizeof g[ng].foto, "https://image.tmdb.org/t/p/h632%s", foto);
        if (!g[ng].nome[0]) continue;
        ng++;
      }
      if (g[i].n && g[i].tmdb[g[i].n - 1] == q->tmdb[t]) continue;   // o mesmo titulo com dois papeis
      g[i].tmdb[g[i].n] = q->tmdb[t]; g[i].tv[g[i].n++] = q->tv[t];
    }
    free(resp);
  }
  pthread_mutex_lock(&trava);
  if (g && q->ger == geracao) {
    for (int alvo = PAR_TITS; alvo >= 2 && out < PAR_MAX; alvo--)   // empate: a ordem dos titulos mais votados
      for (int i = 0; i < ng && out < PAR_MAX; i++) if (g[i].n == alvo) lista[out++] = g[i];
    quantos = out;
    printf("[parceria] %d de %d pessoas em %d titulos\n", out, ng, q->n);
  }
  if (q->n && !respostas) marcarFalha(q->ger);
  pthread_mutex_unlock(&trava);
  free(g); free(q);
  return NULL;
}
void parceria_pedir(long pessoa, const FmCredito *c, int n) {
  Pedido *q = NULL;
  int usado[FM_MAX] = { 0 };
  pthread_t f;
  pthread_mutex_lock(&trava);
  if (pessoa > 0 && n > 0 && (pessoa != atual || (denovoEm && (Sint32)(SDL_GetTicks() - denovoEm) >= 0)) &&
      (q = calloc(1, sizeof *q)) != NULL) { atual = pessoa; quantos = 0; denovoEm = 0; q->ger = ++geracao; q->pessoa = pessoa; }
  pthread_mutex_unlock(&trava);
  if (!q) return;
  if (n > FM_MAX) n = FM_MAX;
  while (q->n < PAR_TITS) {
    int m = -1;
    for (int i = 0; i < n; i++) if (!usado[i] && !c[i].ruido && c[i].tmdb > 0 && (m < 0 || c[i].votos > c[m].votos)) m = i;
    if (m < 0) break;
    usado[m] = 1; q->tmdb[q->n] = c[m].tmdb; q->tv[q->n++] = (unsigned char)(c[m].tv != 0);
  }
  if (pthread_create(&f, NULL, fio, q) == 0) pthread_detach(f);
  else { pthread_mutex_lock(&trava); marcarFalha(q->ger); pthread_mutex_unlock(&trava); free(q); }
}
int parceria_n(void) { int n; pthread_mutex_lock(&trava); n = quantos; pthread_mutex_unlock(&trava); return n; }
int parceria_ler(int i, Parceiro *out) {
  int ok;
  pthread_mutex_lock(&trava);
  ok = i >= 0 && i < quantos;
  if (ok) *out = lista[i];
  pthread_mutex_unlock(&trava);
  return ok;
}
#ifdef NV_SHOT_HOOKS
void parceria_shot(long pessoa, const Parceiro *p, int n) {
  pthread_mutex_lock(&trava);
  atual = pessoa; geracao++; denovoEm = 0; quantos = n > PAR_MAX ? PAR_MAX : n;
  memcpy(lista, p, sizeof *p * (size_t)quantos);
  pthread_mutex_unlock(&trava);
}
#endif
