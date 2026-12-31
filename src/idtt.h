// Titulo de catalogo com id do TMDB/TVDB ("tmdb:693134") -> o mesmo titulo em
// "tt...", para perguntar por fontes e legendas a quem so conhece o IMDb.
//
// POR QUE ISTO EXISTE. Catalogos de add-on (AIOMetadata, Xperience) entregam o
// item com o id do TMDB, e o app guarda esse id de proposito (#524). Os add-ons
// de fontes mais usados declaram so "tt" e "kitsu" no /stream. MEDIDO em
// 31/12/2026 na C9: "tmdb:693134" nao era perguntado a ninguem (0 add-ons em
// 15 ms, "nenhuma fonte serve") e "tt15239678", o mesmo filme, tinha fontes.
// O Nuvio oficial faz a mesma traducao antes de pedir.
//
// A identidade do item nao muda: progresso, lista e cache seguem no id do
// catalogo. So o pedido ao add-on que nao aceita aquele id sai traduzido.
//
// So funcoes estaticas no cabecalho, como armids.h.
#ifndef NV_IDTT_H
#define NV_IDTT_H
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aionotice.h"
#include "idbase.h"
#include "js.h"
#include "rede.h"

#define IDTT_CACHE_N 64
static struct { char chave[48], tt[32]; time_t quando; } idttCache[IDTT_CACHE_N];
static pthread_mutex_t idttTrava = PTHREAD_MUTEX_INITIALIZER;

// Numero do titulo em "tmdb:693134", "tmdb:t1399:1:2" ou "tvdb:383203"; 0 se o
// id e de outro espaco. `*tvdb` diz qual dos dois.
static inline long idtt_numero(const char *id, int *tvdb) {
  const char *p;
  long v = 0;
  int n = 0;
  if (!id) return 0;
  if (!strncmp(id, "tmdb:", 5)) { p = id + 5; if (tvdb) *tvdb = 0; }
  else if (!strncmp(id, "tvdb:", 5)) { p = id + 5; if (tvdb) *tvdb = 1; }
  else return 0;
  if ((*p == 't' || *p == 'm') && p[1] >= '0' && p[1] <= '9') p++;
  for (; *p >= '0' && *p <= '9'; p++) { if (++n > 9) return 0; v = v * 10 + (*p - '0'); }
  return *p == 0 || *p == ':' ? v : 0;
}
static inline int idtt_externo(const char *id) { return idtt_numero(id, NULL) > 0; }

static inline int idttValido(const char *tt) {
  return idbase_e_imdb(tt) && tt[2] && strspn(tt + 2, "0123456789") == strlen(tt + 2);
}

// Portal de hotel ou pagina de erro responde 200 com HTML, e a rede pode cortar o
// corpo no meio: nenhum dos dois prova nada.
static inline int idttJson(const char *c, const char *campo) {
  return aio_json_valid(c) && strstr(c, campo);
}

// 1 = `tt` preenchido; 0 = o TMDB nao tem o IMDb deste titulo; -1 = nao deu para
// saber (rede, chave). BLOQUEIA: nunca no fio da tela. So a falha nao e lembrada.
static inline int idttBase(const char *id, int serie, const char *chaveTmdb, char *tt, size_t nTt) {
  int tvdb = 0, i, vaga = 0, st = 0;
  long num = idtt_numero(id, &tvdb);
  char chave[48], url[256], achado[32] = "", *c;
  time_t agora = time(NULL);
  tt[0] = 0;
  if (!num) return 0;
  snprintf(chave, sizeof chave, "%s:%s:%ld", tvdb ? "tvdb" : "tmdb", serie ? "tv" : "movie", num);
  pthread_mutex_lock(&idttTrava);
  for (i = 0; i < IDTT_CACHE_N; i++)
    if (!strcmp(idttCache[i].chave, chave) && agora - idttCache[i].quando < 6 * 3600) {
      snprintf(tt, nTt, "%s", idttCache[i].tt);
      pthread_mutex_unlock(&idttTrava);
      return tt[0] != 0;
    }
  pthread_mutex_unlock(&idttTrava);
  if (!chaveTmdb || !*chaveTmdb) return -1;
  if (tvdb) {
    const char *p, *f;
    snprintf(url, sizeof url, "https://api.themoviedb.org/3/find/%ld?api_key=%s&external_source=tvdb_id", num, chaveTmdb);
    c = rede_baixar_st(url, 8, NULL, &st);
    if (!c || (st != 404 && (st >= 400 || !idttJson(c, "\"tv_results\"")))) { free(c); return -1; }
    p = js_raiz_array(js_campo_array_raiz(c, serie ? "tv_results" : "movie_results"));
    f = p && *p == '{' ? js_fim(p) : NULL;
    num = f && f > p ? (long)js_num(p, f, "id", 0.0) : 0;
    free(c);
  }
  if (num > 0) {
    snprintf(url, sizeof url, "https://api.themoviedb.org/3/%s/%ld/external_ids?api_key=%s", serie ? "tv" : "movie", num, chaveTmdb);
    c = rede_baixar_st(url, 8, NULL, &st);
    if (!c || (st != 404 && (st >= 400 || !idttJson(c, "\"imdb_id\"")))) { free(c); return -1; }
    if (st != 404) js_texto(c, NULL, "imdb_id", achado, sizeof achado);
    free(c);
    if (!idttValido(achado)) achado[0] = 0;
  }
  pthread_mutex_lock(&idttTrava);
  for (i = 0; i < IDTT_CACHE_N; i++) {
    if (!strcmp(idttCache[i].chave, chave)) { vaga = i; break; }
    if (idttCache[i].quando < idttCache[vaga].quando) vaga = i;
  }
  snprintf(idttCache[vaga].chave, sizeof idttCache[vaga].chave, "%s", chave);
  snprintf(idttCache[vaga].tt, sizeof idttCache[vaga].tt, "%s", achado);
  idttCache[vaga].quando = agora;
  pthread_mutex_unlock(&idttTrava);
  snprintf(tt, nTt, "%s", achado);
  return tt[0] != 0;
}

// O id do /stream inteiro: "tmdb:693134" -> "tt15239678" e
// "tmdb:1399:2:5" -> "tt0944947:2:5". Mesmos retornos de idttBase. Serie sem
// temporada E episodio nao se traduz: nunca se pede um episodio adivinhado.
static inline int idtt_stream(const char *id, const char *tipo, const char *chaveTmdb, char *fora, size_t nFora) {
  char tt[32];
  int serie, t = 0, e = 0, r;
  if (!nFora) return 0;
  fora[0] = 0;
  if (!id || !tipo || !idtt_externo(id)) return 0;
  if (!strcmp(tipo, "movie")) serie = 0;
  else if (!strcmp(tipo, "series")) serie = 1;
  else return 0;
  idbase_episodio(id, &t, &e);
  if (serie && (t < 0 || e <= 0)) return 0;
  if (!serie && idbase_tem_episodio(id)) return 0;
  r = idttBase(id, serie, chaveTmdb, tt, sizeof tt);
  if (r <= 0) return r;
  if (serie) snprintf(fora, nFora, "%s:%d:%d", tt, t, e);
  else snprintf(fora, nFora, "%s", tt);
  return 1;
}
#endif
