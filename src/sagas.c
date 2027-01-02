// Ver sagas.h.
#include "sagas.h"
#include "ajustes.h"
#include "biblioteca.h"
#include "colecoes.h"
#include "dados.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include "vertudo.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAGAS_ARQ    "sagas-v1.txt"
#define SAGAS_MAX    4096
#define SAGAS_BAL    8192            // potencia de dois, o dobro do teto
#define SAGAS_LOTE   24              // respostas por publicacao
#define SAGAS_PAUSA  120             // ms entre pedidos

enum { SG_PEDIR = 1, SG_SEM, SG_COM, SG_FALHOU };
typedef struct { char chave[20]; long id; char nome[96]; unsigned char estado; } Saga;

static SDL_mutex *mtx;
static Saga *tab;
static int nTab, fioVivo, sujo;
static short balde[SAGAS_BAL];       // posicao + 1
static char idioma[16], chaveApi[160];
static SDL_atomic_t revisao;

static int montarChave(const CatItem *ci, char dst[20]) {
  if (!ci || !strcmp(ci->tipo, "series")) return 0;
  if (!strncmp(ci->imdb, "tt", 2) && strlen(ci->imdb) < 20 && !strchr(ci->imdb, ':'))
    snprintf(dst, 20, "%s", ci->imdb);
  else if (!strncmp(ci->imdb, "tmdb:", 5) && atol(ci->imdb + 5) > 0) snprintf(dst, 20, "%ld", atol(ci->imdb + 5));
  else if (ci->tmdb > 0) snprintf(dst, 20, "%ld", ci->tmdb);
  else return 0;
  return 1;
}
// Com a trava.
static Saga *achar(const char *chave, int criar) {
  unsigned h = 2166136261u;
  for (const char *p = chave; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  for (;; h++) {
    short *b = &balde[h & (SAGAS_BAL - 1)];
    if (*b) { if (!strcmp(tab[*b - 1].chave, chave)) return &tab[*b - 1]; continue; }
    if (!criar || nTab >= SAGAS_MAX) return NULL;
    Saga *s = &tab[nTab++];
    memset(s, 0, sizeof *s);
    snprintf(s->chave, sizeof s->chave, "%s", chave);
    *b = (short)nTab;
    return s;
  }
}
static char *proximaLinha(char **resto) {
  char *l = *resto, *f = l ? strchr(l, '\n') : NULL;
  if (f) *f++ = 0;
  *resto = f;
  return l;
}
// Com a trava. O nome vem do TMDB no idioma da interface: outro idioma, outra
// tabela.
static void carregar(void) {
  const char *lang = desc_tmdb_idioma();
  if (!tab && !(tab = calloc(SAGAS_MAX, sizeof *tab))) return;
  if (!strcmp(idioma, lang)) return;
  snprintf(idioma, sizeof idioma, "%s", lang);
  nTab = 0; memset(balde, 0, sizeof balde);
  char *txt = dados_ler(SAGAS_ARQ), *resto = txt;
  char *linha = proximaLinha(&resto);
  if (linha && !strcmp(linha, idioma))
    while ((linha = proximaLinha(&resto))) {
      char *id = strchr(linha, '\t'), *nome = id ? strchr(id + 1, '\t') : NULL;
      if (!nome || id == linha || id - linha >= 20) continue;
      *id++ = 0; *nome++ = 0;
      Saga *s = achar(linha, 1);
      if (!s) break;
      s->id = atol(id); s->estado = s->id > 0 ? SG_COM : SG_SEM;
      snprintf(s->nome, sizeof s->nome, "%s", nome);
    }
  free(txt);
}
static int pronto(void) {
  if (!mtx) mtx = SDL_CreateMutex();
  if (!mtx) return 0;
  SDL_LockMutex(mtx);
  carregar();
  if (tab) return 1;
  SDL_UnlockMutex(mtx);
  return 0;
}
static void gravar(void) {
  size_t cap = 32, k;
  SDL_LockMutex(mtx);
  for (int i = 0; i < nTab; i++) cap += 48 + strlen(tab[i].nome);
  char *txt = malloc(cap);
  if (txt) {
    k = (size_t)snprintf(txt, cap, "%s\n", idioma);
    for (int i = 0; i < nTab; i++)
      if (tab[i].estado == SG_COM || tab[i].estado == SG_SEM)
        k += (size_t)snprintf(txt + k, cap - k, "%s\t%ld\t%s\n", tab[i].chave, tab[i].id, tab[i].nome);
  }
  SDL_UnlockMutex(mtx);
  if (txt) dados_gravar_leve(SAGAS_ARQ, txt);
  free(txt);
}

// "Dune Collection" / "Duna - Coleção" / "Coleção Duna": a prancha mostra so
// o nome da saga; a palavra ja esta na linha de baixo.
static void nomeLimpo(char *nome) {
  static const char *fim[] = { " - Coleção", " (Coleção)", " - Colección", " - Collezione", " Collection", " Coleção" };
  static const char *ini[] = { "Coleção ", "Colección ", "Collection " };
  size_t n = strlen(nome);
  for (size_t i = 0; i < sizeof fim / sizeof *fim; i++) {
    size_t k = strlen(fim[i]);
    if (n > k && !strcmp(nome + n - k, fim[i])) { nome[n - k] = 0; return; }
  }
  for (size_t i = 0; i < sizeof ini / sizeof *ini; i++) {
    size_t k = strlen(ini[i]);
    if (n > k && !strncmp(nome, ini[i], k)) { memmove(nome, nome + k, n - k + 1); return; }
  }
}
int sagas_ler(const char *json, long *id, char *nome, size_t n) {
  *id = 0; if (n) nome[0] = 0;
  const char *b = json ? strstr(json, "\"belongs_to_collection\"") : NULL;
  if (!b) return -1;
  // Filme sem saga traz null, e o proximo '{' ja e de outro campo.
  b = strchr(b, ':');
  while (b && (*++b == ' ' || *b == '\n' || *b == '\t' || *b == '\r')) {}
  if (!b || *b != '{') return b && !strncmp(b, "null", 4) ? 0 : -1;
  const char *f = js_fim(b);
  *id = (long)js_num(b, f, "id", 0.0);
  js_texto(b, f, "name", nome, n);
  nomeLimpo(nome);
  for (char *p = nome; *p; p++) if (*p == '\t' || *p == '\n') *p = ' ';
  return *id > 0 && nome[0] ? 1 : 0;
}

static int fio(void *arg) {
  int lote = 0;
  (void)arg;
  for (;;) {
    char chave[20] = "", url[360], nome[96], lang[16];
    long id = 0;
    int st = 0, r = -1;
    SDL_LockMutex(mtx);
    for (int i = 0; i < nTab && !chave[0]; i++)
      if (tab[i].estado == SG_PEDIR) snprintf(chave, sizeof chave, "%s", tab[i].chave);
    snprintf(lang, sizeof lang, "%s", idioma);
    snprintf(url, sizeof url, "https://api.themoviedb.org/3/movie/%s?api_key=%s&language=%s", chave, chaveApi, lang);
    if (!chave[0]) { fioVivo = 0; SDL_UnlockMutex(mtx); break; }
    SDL_UnlockMutex(mtx);
    char *txt = rede_baixar_st(url, 12, NULL, &st);
    if (st == 404) r = 0;
    else if (st >= 200 && st < 300) r = sagas_ler(txt, &id, nome, sizeof nome);
    free(txt);
    SDL_LockMutex(mtx);
    Saga *s = !strcmp(lang, idioma) ? achar(chave, 0) : NULL;
    if (s) {
      s->estado = r > 0 ? SG_COM : r == 0 ? SG_SEM : SG_FALHOU;
      s->id = r > 0 ? id : 0;
      snprintf(s->nome, sizeof s->nome, "%s", r > 0 ? nome : "");
    }
    // Chave recusada ou limite estourado: o resto fica para a proxima sessao.
    if (st == 401 || st == 429)
      for (int i = 0; i < nTab; i++) if (tab[i].estado == SG_PEDIR) tab[i].estado = SG_FALHOU;
    sujo = 1;
    SDL_UnlockMutex(mtx);
    if (++lote >= SAGAS_LOTE) { lote = 0; SDL_AtomicAdd(&revisao, 1); }
    SDL_Delay(SAGAS_PAUSA);
  }
  if (lote) SDL_AtomicAdd(&revisao, 1);
  if (sujo) { sujo = 0; gravar(); }
  return 0;
}

int sagas_de(const CatItem *ci, long *id, char *nome, size_t n) {
  char chave[20];
  const char *api = desc_chave_tmdb();
  int r = -1;
  if (!montarChave(ci, chave)) return 0;
  // Sem o TMDB a saga guardada nao abre (a lista dela vem de la): cada filme
  // fica no proprio mosaico, senao os da saga somem atras de uma porta fechada.
  if (!api || !api[0]) return -1;
  if (!pronto()) return -1;
  Saga *s = achar(chave, 0);
  if (s && s->estado == SG_SEM) r = 0;
  else if (s && s->estado == SG_COM) {
    r = 1; *id = s->id; snprintf(nome, n, "%s", s->nome);
  }
  SDL_UnlockMutex(mtx);
  return r;
}
void sagas_pedir(const CatItem *ci) {
  char chave[20];
  const char *api = desc_chave_tmdb();
  int abrir = 0;
  // "Coleções e sagas" desligado em Ajustes: nenhuma consulta de saga.
  if (!api || !api[0] || !ajustes_tmdb_col() || !montarChave(ci, chave) || !pronto()) return;
  Saga *s = achar(chave, 1);
  if (s && !s->estado) {
    s->estado = SG_PEDIR;
    snprintf(chaveApi, sizeof chaveApi, "%s", api);
    if (!fioVivo) abrir = fioVivo = 1;
  }
  SDL_UnlockMutex(mtx);
  if (!abrir) return;
  SDL_Thread *t = SDL_CreateThread(fio, "nv-sagas", NULL);
  if (t) SDL_DetachThread(t);
  else { SDL_LockMutex(mtx); fioVivo = 0; SDL_UnlockMutex(mtx); }
}
unsigned sagas_revisao(void) { return (unsigned)SDL_AtomicGet(&revisao); }

void sagas_abrir(long id, const char *nome) {
  // vertudo_colecao guarda o ponteiro da pasta, nao uma copia.
  static ColFolder pasta;
  static ColSource fonte;
  if (id <= 0) return;
  memset(&pasta, 0, sizeof pasta);
  memset(&fonte, 0, sizeof fonte);
  snprintf(pasta.id, sizeof pasta.id, "saga-%ld", id);
  snprintf(pasta.title, sizeof pasta.title, "%s", nome);
  snprintf(fonte.prov, sizeof fonte.prov, "tmdb");
  snprintf(fonte.tmdbTipo, sizeof fonte.tmdbTipo, "COLLECTION");
  snprintf(fonte.midia, sizeof fonte.midia, "MOVIE");
  fonte.tmdbId = id;
  pasta.sources = &fonte;
  pasta.nSources = 1;
  vertudo_colecao(&pasta);
}
void sagas_ligar(void) {
  static const BibSagas s = { sagas_de, sagas_pedir, sagas_revisao, sagas_abrir };
  biblioteca_sagas(&s);
}
