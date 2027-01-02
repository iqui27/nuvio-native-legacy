// Ver equipe.h.
#include "equipe.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EQ_DENOVO_MS 30000u
typedef struct { char imdb[32]; long tmdb; int serie, ger; } EqPedido;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static EquipePessoa lista[EQ_N][EQ_MAX];
static int quantos[EQ_N], geracao;
static char chaveAtual[64];
static Uint32 denovoEm;   // sem resposta: quando o mesmo titulo pode pedir outra vez (0 = nao precisa)

static int grupoDe(const char *dep, const char *job) {
  if (!strcmp(dep, "Directing")) return !strcmp(job, "Director") ? EQ_DIRECAO : -1;
  if (!strcmp(dep, "Writing") || !strcmp(dep, "Creator")) return EQ_ROTEIRO;
  if (!strcmp(dep, "Production")) return strstr(job, "Producer") ? EQ_PRODUCAO : -1;
  if (!strcmp(dep, "Sound")) return strstr(job, "Composer") || !strcmp(job, "Music") ? EQ_MUSICA : -1;
  return -1;
}
static void juntar(EquipePessoa (*v)[EQ_MAX], int *n, int g, const EquipePessoa *p) {
  int i;
  for (i = 0; i < n[g]; i++) if (v[g][i].id == p->id) { if (p->eps > v[g][i].eps) v[g][i].eps = p->eps; return; }
  if (n[g] >= EQ_MAX) return;
  // Por numero de episodios; empate fica na ordem do TMDB.
  for (i = n[g]; i > 0 && v[g][i - 1].eps < p->eps; i--) v[g][i] = v[g][i - 1];
  v[g][i] = *p; n[g]++;
}
static void ler(const char *resp, EquipePessoa (*v)[EQ_MAX], int *n) {
  const char *p = js_array(resp, NULL, "crew");
  for (; p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *j;
    EquipePessoa e;
    char dep[48] = "", foto[96] = "", job[64] = "";
    int g;
    memset(&e, 0, sizeof e);
    e.id = (long)js_num(p, f, "id", 0.0);
    js_texto(p, f, "name", e.nome, sizeof e.nome);
    js_texto(p, f, "department", dep, sizeof dep);
    js_texto(p, f, "profile_path", foto, sizeof foto);
    if (foto[0] == '/') snprintf(e.foto, sizeof e.foto, "https://image.tmdb.org/t/p/h632%s", foto);
    if (!e.id || !e.nome[0]) continue;
    j = js_array(p, f, "jobs");
    if (!j) {
      js_texto(p, f, "job", job, sizeof job);
      snprintf(e.funcao, sizeof e.funcao, "%s", job);
      if ((g = grupoDe(dep, job)) >= 0) juntar(v, n, g, &e);
    }
    for (; j && j < f; j = js_prox(js_fim(j))) {
      const char *fj = js_fim(j);
      js_texto(j, fj, "job", job, sizeof job);
      e.eps = (int)js_num(j, fj, "episode_count", 0.0);
      snprintf(e.funcao, sizeof e.funcao, "%s", job);
      if ((g = grupoDe(dep, job)) >= 0) juntar(v, n, g, &e);
    }
  }
}
static void publicar(const char *resp, int ger) {
  EquipePessoa (*v)[EQ_MAX] = calloc(EQ_N, sizeof *v);
  int n[EQ_N] = { 0 };
  if (!v) return;
  ler(resp, v, n);
  pthread_mutex_lock(&trava);
  if (ger == geracao) { memcpy(lista, v, sizeof lista); memcpy(quantos, n, sizeof quantos); }
  pthread_mutex_unlock(&trava);
  printf("[equipe] direcao %d, roteiro %d, producao %d, musica %d\n", n[0], n[1], n[2], n[3]);
  free(v);
}
static void marcarFalha(int ger) {
  pthread_mutex_lock(&trava);
  if (ger == geracao && !(denovoEm = SDL_GetTicks() + EQ_DENOVO_MS)) denovoEm = 1;
  pthread_mutex_unlock(&trava);
}
static void *fio(void *arg) {
  EqPedido *q = (EqPedido *)arg;
  const char *k = desc_chave_tmdb_reserva();
  char api[256], *resp;
  long id = q->tmdb;
  int falhou = 1;
  if (k && k[0]) {
    if (id <= 0) {
      snprintf(api, sizeof api, "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id", q->imdb, k);
      if ((resp = rede_baixar(api, 8)) != NULL) {
        const char *v = js_array(resp, NULL, q->serie ? "tv_results" : "movie_results");
        if (v) id = (long)js_num(v, js_fim(v), "id", 0.0);
        if (id <= 0) falhou = 0;   // o TMDB respondeu: nao conhece o titulo
        free(resp);
      }
    }
    if (id > 0) {
      snprintf(api, sizeof api, "https://api.themoviedb.org/3/%s/%ld/%s?api_key=%s", q->serie ? "tv" : "movie", id,
               q->serie ? "aggregate_credits" : "credits", k);
      if ((resp = rede_baixar(api, 8)) != NULL) { publicar(resp, q->ger); free(resp); falhou = 0; }
    }
  }
  if (falhou) marcarFalha(q->ger);
  free(q);
  return NULL;
}
static void chaveDe(const CatItem *item, char *dst, size_t n) {
  size_t i = 0;
  char tt[32] = "";
  if (!strncmp(item->imdb, "tt", 2))
    while (item->imdb[i] && item->imdb[i] != ':' && i + 1 < sizeof tt) { tt[i] = item->imdb[i]; i++; }
  tt[i] = 0;
  snprintf(dst, n, "%s|%ld", tt, item->tmdb);
}
void equipe_pedir(const CatItem *item) {
  char chave[64];
  EqPedido *q = NULL;
  if (!item || (strncmp(item->imdb, "tt", 2) && item->tmdb <= 0)) return;
  chaveDe(item, chave, sizeof chave);
  pthread_mutex_lock(&trava);
  if (strcmp(chave, chaveAtual) || (denovoEm && (Sint32)(SDL_GetTicks() - denovoEm) >= 0)) {
    denovoEm = 0;
    snprintf(chaveAtual, sizeof chaveAtual, "%s", chave);
    memset(quantos, 0, sizeof quantos);
    geracao++;
    if ((q = (EqPedido *)calloc(1, sizeof *q)) != NULL) {
      snprintf(q->imdb, sizeof q->imdb, "%.*s", (int)strcspn(chave, "|"), chave);
      q->tmdb = item->tmdb; q->serie = !strcmp(item->tipo, "series"); q->ger = geracao;
    }
  }
  pthread_mutex_unlock(&trava);
  if (q) { pthread_t f; if (pthread_create(&f, NULL, fio, q) == 0) pthread_detach(f); else { marcarFalha(q->ger); free(q); } }
}
int equipe_n(int g) {
  int n;
  if (g < 0 || g >= EQ_N) return 0;
  pthread_mutex_lock(&trava); n = quantos[g]; pthread_mutex_unlock(&trava);
  return n;
}
int equipe_pessoa(int g, int i, EquipePessoa *out) {
  int ok;
  if (g < 0 || g >= EQ_N) return 0;
  pthread_mutex_lock(&trava);
  ok = i >= 0 && i < quantos[g];
  if (ok) *out = lista[g][i];
  pthread_mutex_unlock(&trava);
  return ok;
}
#ifdef NV_SHOT_HOOKS
void equipe_shot(const CatItem *item, const char *json) {
  chaveDe(item, chaveAtual, sizeof chaveAtual);
  geracao++; denovoEm = 0;
  publicar(json, geracao);
}
#endif
