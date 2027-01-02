// Ver spotpessoa.h: o porque do debounce e do cache.
#include "spotpessoa.h"
#include "buscanorm.h"
#include "descoberta.h"
#include "rede.h"
#include "js.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SPP_CACHE 8
#define SPP_TERMO 96

typedef struct {
  char termo[SPP_TERMO];   // normalizado
  int  n;                  // -1 = pessoas ainda nao vieram (so os titulos): pendente ou falhou
  SpotPessoa p[SPP_MAX];
  int nt;                  // titulos: -1 = ainda nao
  SpotTitulo t[SPT_MAX];
  unsigned uso;
} Resp;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Resp cache[SPP_CACHE];
static unsigned relogioUso, geracao;
static char querido[SPP_TERMO];     // o que o campo tem agora (normalizado)
static unsigned queridoDesde;
static char emVoo[SPP_TERMO];
static int  fioVivo, disparos;
static int  termoMudou, falhou;
static char *(*baixarTeste)(const char *url);

// --- leitura ------------------------------------------------------------------
// Nome escrito por inteiro acha tambem quem o TMDB mede como pouco popular: e
// o caso de quase todo fotografo e compositor de filme antigo. Ator homonimo
// sem popularidade continua fora.
static int extrair(const char *json, SpotPessoa *out, int max, const char *termo) {
  const char *r;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  r = js_array(json, NULL, "results");
  while (r && n < max) {
    const char *fr = js_fim(r), *kf, *lim;
    SpotPessoa s;
    char cam[128] = "";
    memset(&s, 0, sizeof s);
    if (!fr) break;
    // Os campos da pessoa vem ANTES de known_for no TMDB, e known_for tem
    // "id" e "name" proprios: a leitura do id para no comeco dele.
    kf = js_array(r, fr, "known_for");
    lim = kf ? kf : fr;
    s.tmdb = (long)js_num(r, lim, "id", 0.0);
    if (s.tmdb <= 0) s.tmdb = (long)js_num(r, fr, "id", 0.0);
    double pop = js_num(r, lim, "popularity", -1.0);
    if (pop < 0.0) pop = js_num(r, fr, "popularity", -1.0);
    if (!js_texto_raiz_em(r, fr, "name", s.nome, sizeof s.nome)) s.nome[0] = 0;
    if (js_texto_raiz_em(r, fr, "profile_path", cam, sizeof cam) && cam[0] == '/')
      snprintf(s.foto, sizeof s.foto, "https://image.tmdb.org/t/p/w342%s", cam);
    { char nn[SPP_TERMO] = "", dep[32] = "";
      busca_normalizar(s.nome, nn, sizeof nn);
      js_texto(r, lim, "known_for_department", dep, sizeof dep);
      int exato = termo && !strcmp(nn, termo) && dep[0] && strcmp(dep, "Acting");
      if (!exato && pop >= 0.0 && (s.foto[0] ? pop < 1.0 : pop < 5.0)) { r = js_prox(fr); continue; } }
    { const char *k = kf; size_t z = 0; int nk = 0;
      while (k && nk < 3) {
        const char *fk = js_fim(k);
        char t[96] = "", tipo[16] = "";
        if (!fk) break;
        if (!js_texto(k, fk, "title", t, sizeof t)) js_texto(k, fk, "name", t, sizeof t);
        js_texto(k, fk, "media_type", tipo, sizeof tipo);
        if (!s.tituloTmdb && (!strcmp(tipo, "movie") || !strcmp(tipo, "tv"))) {
          s.tituloTmdb = (long)js_num(k, fk, "id", 0.0);
          snprintf(s.tituloTipo, sizeof s.tituloTipo, "%s", tipo);
        }
        if (t[0]) {
          size_t l = strlen(t);
          if (z && z + 5 < sizeof s.conhecido) { memcpy(s.conhecido + z, " \xc2\xb7 ", 4); z += 4; }
          if (z + l + 1 >= sizeof s.conhecido) break;
          memcpy(s.conhecido + z, t, l); z += l; s.conhecido[z] = 0;
          snprintf(s.filmes[nk].nome, sizeof s.filmes[nk].nome, "%s", t);
          js_texto(k, fk, "poster_path", s.filmes[nk].poster, sizeof s.filmes[nk].poster);
          nk++;
        }
        k = js_prox(fk);
      } }
    if (s.tmdb > 0 && s.nome[0] && s.tituloTmdb > 0) out[n++] = s;
    r = js_prox(fr);
  }
  return n;
}

// --- titulos -----------------------------------------------------------------
static const char *pularArtigoNorm(const char *s) {
  static const char *const art[] = {
    "the ", "an ", "los ", "las ", "les ", "os ", "as ", "el ", "la ", "le ", "a ", "o ", NULL
  };
  if (!s) return "";
  for (int i = 0; art[i]; i++) {
    size_t len = strlen(art[i]);
    if (!strncmp(s, art[i], len) && s[len]) return s + len;
  }
  return s;
}
int spottitulo_nome(const char *t, const char *alvo) {
  size_t n = strlen(alvo);
  const char *p, *st, *sq;
  if (!strcmp(t, alvo)) return 100;
  sq = pularArtigoNorm(alvo);
  st = pularArtigoNorm(t);
  // Variante com artigo vale menos que o literal: "The Office" fica atras de
  // "Office" quando o alvo e "Office", mas ainda na frente do prefixo.
  if (sq == alvo && st != t && !strcmp(st, alvo)) return 90;
  if (!strncmp(t, alvo, n)) return 80;
  if (sq == alvo && st != t && !strncmp(st, alvo, n)) return 70;
  for (p = t; (p = strstr(p, alvo)) != NULL; p++)
    if (p > t && (p[-1] == ' ' || p[-1] == ':' || p[-1] == '-')) return 60;
  return strstr(t, alvo) ? 40 : 0;
}

int spottitulo_extrair(const char *json, int serie, SpotTitulo *out, int max) {
  const char *r = json ? js_array(json, NULL, "results") : NULL;
  int n = 0;
  while (r && n < max) {
    const char *f = js_fim(r);
    char nome[200] = "", orig[200] = "", data[16] = "";
    SpotTitulo t;
    if (!f) break;
    memset(&t, 0, sizeof t);
    t.serie = serie;
    t.tmdb = (long)js_num(r, f, "id", 0.0);
    t.pop = (float)js_num(r, f, "popularity", 0.0);
    t.votos = (int)js_num(r, f, "vote_count", 0.0);
    t.nota = (int)(js_num(r, f, "vote_average", 0.0) * 10.0 + 0.5);
    js_texto(r, f, serie ? "name" : "title", nome, sizeof nome);
    js_texto(r, f, serie ? "original_name" : "original_title", orig, sizeof orig);
    js_texto(r, f, serie ? "first_air_date" : "release_date", data, sizeof data);
    js_texto(r, f, "poster_path", t.poster, sizeof t.poster);
    js_texto(r, f, "backdrop_path", t.fundo, sizeof t.fundo);
    if (t.poster[0] != '/') t.poster[0] = 0;
    if (t.fundo[0] != '/') t.fundo[0] = 0;
    t.ano = atoi(data);
    busca_normalizar(nome, t.nomeN, sizeof t.nomeN);
    busca_normalizar(orig, t.origN, sizeof t.origN);
    if (t.tmdb > 0 && t.nomeN[0]) out[n++] = t;
    r = js_prox(f);
  }
  return n;
}
static int anoDe(const char *meta) {
  int a = meta && meta[0] >= '1' && meta[0] <= '2' ? atoi(meta) : 0;
  return a >= 1870 && a <= 2200 ? a : 0;
}
int spottitulo_casa(const SpotTitulo *v, int n, const CatItem *ci) {
  int i, serie, ano, achou = -1, homonimos = 0, maior = -1;
  long outros = 0;
  long id;
  char nome[320];
  if (!v || !ci) return -1;
  serie = !strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "tv");
  id = ci->tmdb > 0 ? ci->tmdb : !strncmp(ci->imdb, "tmdb:", 5) ? atol(ci->imdb + 5) : 0;
  if (id > 0) {
    for (i = 0; i < n; i++) if (v[i].tmdb == id && v[i].serie == serie) return i;
    return -1;
  }
  ano = anoDe(ci->meta);
  busca_normalizar(ci->titulo, nome, sizeof nome);
  for (i = 0; i < n; i++) {
    if (v[i].serie != serie || (strcmp(v[i].nomeN, nome) && strcmp(v[i].origN, nome))) continue;
    homonimos++;
    if (maior < 0) maior = i;
    else if (v[i].votos > v[maior].votos) { outros += v[maior].votos; maior = i; }
    else outros += v[i].votos;
    if (ano && v[i].ano) {
      int d = abs(ano - v[i].ano);
      if (d == 0) return i;
      if (d == 1 && achou < 0) achou = i;
    } else if (!ano) achou = i;
  }
  // Sem ano e com homonimos so vale quem domina de longe ("Silo": 3.018 votos
  // contra 0). Quando a ficha traz o ano, o casamento passa a ser exato.
  if (!ano && homonimos > 1) return v[maior].votos >= 50 && v[maior].votos >= 20 * (outros + 1) ? maior : -1;
  return achou;
}
int spottitulo_placar(const char *alvo, const CatItem *ci, const SpotTitulo *t, int daPessoa) {
  char nome[320];
  int c, k;
  float texto, fama;
  busca_normalizar(ci->titulo, nome, sizeof nome);
  c = spottitulo_nome(nome, alvo);
  if (t) {
    if ((k = spottitulo_nome(t->nomeN, alvo)) > c) c = k;
    if ((k = spottitulo_nome(t->origN, alvo)) > c) c = k;
    if (!c) c = 60;   // o TMDB casou por um titulo alternativo
  }
  texto = c >= 100 ? 1.0f : c >= 90 ? .95f : c >= 80 ? .82f : c >= 70 ? .78f : c >= 60 ? .62f : c >= 40 ? .30f : 0.0f;
  if (t) {
    fama = .75f * fminf(1.0f, log10f(1.0f + (float)t->votos) / 4.3f)
         + .25f * fminf(1.0f, log10f(1.0f + t->pop) / 2.3f);
  } else fama = (ci->nota > 0 ? .10f : 0.0f) + (ci->poster[0] ? .03f : 0.0f) - (anoDe(ci->meta) ? 0.0f : .12f);
  return (int)(1000.0f * (.58f * texto + .36f * fama + (daPessoa ? .06f : 0.0f)) + .5f);
}

int spotpessoa_extrair(const char *json, SpotPessoa *out, int max) { return extrair(json, out, max, NULL); }

// --- cache ----------------------------------------------------------------------
static Resp *achar(const char *termo) {
  int i;
  for (i = 0; i < SPP_CACHE; i++)
    if (cache[i].termo[0] && !strcmp(cache[i].termo, termo)) return &cache[i];
  return NULL;
}
static Resp *vaga(void) {
  int i, v = 0;
  for (i = 0; i < SPP_CACHE; i++) {
    if (!cache[i].termo[0]) return &cache[i];
    if (cache[i].uso < cache[v].uso) v = i;
  }
  return &cache[v];
}

// Os titulos chegam antes e ja criam a entrada: sozinhos nao sao a resposta.
static int respondido(const Resp *r) { return r && r->n >= 0; }

static void codificar(const char *s, char *dst, size_t cap) {
  size_t z = 0;
  const unsigned char *c;
  for (c = (const unsigned char *)s; *c && z + 4 < cap; c++) {
    if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9')) dst[z++] = (char)*c;
    else if (*c == ' ') dst[z++] = '+';
    else { snprintf(dst + z, 4, "%%%02X", *c); z += 3; }
  }
  dst[z] = 0;
}

// Com a trava. Uma falha antiga nao bloqueia uma nova edicao do mesmo termo.
static void concluir(int erro) {
  if (erro && !termoMudou) {
    falhou = 1;
    geracao++;
  }
  emVoo[0] = 0;
  fioVivo = 0;
}

static void *fio(void *arg) {
  char termo[SPP_TERMO], url[700], enc[300], *corpo;
  const char *chave = desc_chave_tmdb();
  SpotPessoa p[SPP_MAX];
  SpotTitulo *tit = malloc(sizeof *tit * SPT_MAX);
  int n = -1, nt = -1;
  (void)arg;
  pthread_mutex_lock(&trava);
  snprintf(termo, sizeof termo, "%s", emVoo);
  pthread_mutex_unlock(&trava);
  if ((!chave || !chave[0]) && baixarTeste) chave = "TESTE";
  if (chave && chave[0]) {
    codificar(termo, enc, sizeof enc);
    // Filmes e series antes das pessoas: sao eles que ordenam a lista.
    for (int s = 0; s < 2 && tit; s++) {
      snprintf(url, sizeof url, "https://api.themoviedb.org/3/search/%s?api_key=%s"
               "&language=%s&include_adult=false&page=1&query=%s", s ? "tv" : "movie", chave, desc_tmdb_idioma(), enc);
      corpo = baixarTeste ? baixarTeste(url) : rede_baixar(url, 6);
      if (!corpo) continue;
      if (nt < 0) nt = 0;
      nt += spottitulo_extrair(corpo, s, tit + nt, SPT_MAX / 2);
      free(corpo);
    }
    if (nt >= 0) {
      pthread_mutex_lock(&trava);
      Resp *r = achar(termo);
      if (!r) { r = vaga(); snprintf(r->termo, sizeof r->termo, "%s", termo); r->n = -1; }
      r->nt = nt; memcpy(r->t, tit, sizeof *tit * (size_t)nt);
      r->uso = ++relogioUso; geracao++;
      pthread_mutex_unlock(&trava);
    }
    snprintf(url, sizeof url, "https://api.themoviedb.org/3/search/person?api_key=%s"
             "&language=%s&include_adult=false&page=1&query=%s", chave, desc_tmdb_idioma(), enc);
    corpo = baixarTeste ? baixarTeste(url) : rede_baixar(url, 10);
    if (corpo) { n = extrair(corpo, p, SPP_MAX, termo); free(corpo); }
  }
  pthread_mutex_lock(&trava);
  if (n >= 0) {
    Resp *r = achar(termo);
    if (!r) { r = vaga(); r->nt = -1; }
    snprintf(r->termo, sizeof r->termo, "%s", termo);
    r->n = n;
    memcpy(r->p, p, sizeof(SpotPessoa) * (size_t)n);
    r->uso = ++relogioUso;
    geracao++;
  }
  concluir(n < 0);
  pthread_mutex_unlock(&trava);
  free(tit);
  printf("[spotlight] tmdb: %d titulos, %d pessoas\n", nt, n);
  fflush(stdout);
  return NULL;
}

void spotpessoa_pedir(const char *termo, unsigned agora) {
  char t[SPP_TERMO];
  busca_normalizar(termo ? termo : "", t, sizeof t);
  pthread_mutex_lock(&trava);
  if (strcmp(t, querido)) {
    snprintf(querido, sizeof querido, "%s", t);
    queridoDesde = agora;
    termoMudou = 1;
    falhou = 0;
  }
  pthread_mutex_unlock(&trava);
}

void spotpessoa_atualizar(unsigned agora) {
  pthread_t t;
  pthread_mutex_lock(&trava);
  if (fioVivo || falhou || busca_codepoints(querido) < SPP_MIN_CP || agora - queridoDesde < SPP_ESPERA_MS ||
      respondido(achar(querido)) || (!desc_chave_tmdb()[0] && !baixarTeste)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  snprintf(emVoo, sizeof emVoo, "%s", querido);
  termoMudou = 0;
  fioVivo = 1;
  disparos++;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fio, NULL) != 0) {
    pthread_mutex_lock(&trava);
    concluir(1);
    pthread_mutex_unlock(&trava);
  } else pthread_detach(t);
}

int spotpessoa_n(const char *termo) {
  char t[SPP_TERMO];
  Resp *r;
  int n;
  busca_normalizar(termo ? termo : "", t, sizeof t);
  pthread_mutex_lock(&trava);
  r = achar(t);
  n = r ? r->n : -1;
  if (!respondido(r) && falhou && !strcmp(t, querido)) n = SPP_FALHOU;
  if (r) r->uso = ++relogioUso;
  pthread_mutex_unlock(&trava);
  return n;
}

int spotpessoa_item(const char *termo, int i, SpotPessoa *out) {
  char t[SPP_TERMO];
  Resp *r;
  int ok = 0;
  busca_normalizar(termo ? termo : "", t, sizeof t);
  pthread_mutex_lock(&trava);
  r = achar(t);
  if (r && i >= 0 && i < r->n && out) { *out = r->p[i]; ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

unsigned spotpessoa_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&trava);
  g = geracao;
  pthread_mutex_unlock(&trava);
  return g;
}

void spotpessoa_teste(char *(*baixar)(const char *url)) { baixarTeste = baixar; }
int  spotpessoa_disparos(void) { return disparos; }

int spottitulo_lista(const char *termo, SpotTitulo *out, int max) {
  char t[SPP_TERMO];
  Resp *r;
  int n = -1;
  busca_normalizar(termo ? termo : "", t, sizeof t);
  pthread_mutex_lock(&trava);
  r = achar(t);
  if (r && r->nt >= 0) {
    n = r->nt;
    if (out) memcpy(out, r->t, sizeof *out * (size_t)(n < max ? n : max));
    if (out && n > max) n = max;
  }
  pthread_mutex_unlock(&trava);
  return n;
}
int spottitulo_n(const char *termo) { return spottitulo_lista(termo, NULL, 0); }
int spotpessoa_vem(const char *termo) {
  return (desc_chave_tmdb()[0] || baixarTeste) && spotpessoa_n(termo) == -1;
}
