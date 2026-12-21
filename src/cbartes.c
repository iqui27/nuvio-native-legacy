// CINEMA B · fundos por secao. Ver cbartes.h.
#include "cbartes.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <pthread.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int ger; char imdb[32]; long tmdb; int serie; char hero[512]; } CbaPedido;
typedef struct { char fp[96]; double nota; } CbaImg;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int geracao, buscando, nUrl;
static char chaveAtual[48];
static char url[CBARTES_MAX][160];

static int cmpNota(const void *a, const void *b) {
  const CbaImg *x = (const CbaImg *)a, *y = (const CbaImg *)b;
  return x->nota < y->nota ? 1 : x->nota > y->nota ? -1 : 0;
}

// Miniatura em cinza MW x MH (media por area). 0 = nao decodificou.
#define MW 64
#define MH 36
typedef struct { float g[MH][MW]; } CbaMini;
static int miniatura(const char *dados, long n, CbaMini *m) {
  SDL_RWops *rw;
  SDL_Surface *s0, *s;
  int cx, cy, x, y;
  if (!dados || n <= 0) return 0;
  rw = SDL_RWFromConstMem(dados, (int)n);
  s0 = rw ? IMG_Load_RW(rw, 1) : NULL;
  if (!s0) return 0;
  s = SDL_ConvertSurfaceFormat(s0, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(s0);
  if (!s || s->w < MW / 2 || s->h < MH / 2) { if (s) SDL_FreeSurface(s); return 0; }
  for (cy = 0; cy < MH; cy++)
    for (cx = 0; cx < MW; cx++) {
      int x0 = cx * s->w / MW, x1 = (cx + 1) * s->w / MW, y0 = cy * s->h / MH, y1 = (cy + 1) * s->h / MH;
      double soma = 0;
      long k = 0;
      if (x1 <= x0) x1 = x0 + 1;
      if (y1 <= y0) y1 = y0 + 1;
      for (y = y0; y < y1 && y < s->h; y++) {
        const unsigned char *l = (const unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch;
        for (x = x0; x < x1 && x < s->w; x++, k++)
          soma += 0.299 * l[x * 4] + 0.587 * l[x * 4 + 1] + 0.114 * l[x * 4 + 2];
      }
      m->g[cy][cx] = k ? (float)(soma / (double)k) : 0.0f;
    }
  SDL_FreeSurface(s);
  return 1;
}
static int baixarMini(const char *u, CbaMini *m) {
  long n = 0;
  char *dados;
  int ok;
  if (!u || !u[0]) return 0;
  dados = rede_baixar_bin(u, 8, &n);
  ok = miniatura(dados, n, m);
  free(dados);
  return ok;
}
static float amostra(const CbaMini *m, float x, float y, int *ok) {
  int x0, y0;
  float fx, fy;
  if (x < 0 || y < 0 || x > MW - 1.001f || y > MH - 1.001f) { *ok = 0; return 0; }
  x0 = (int)x; y0 = (int)y; fx = x - x0; fy = y - y0;
  *ok = 1;
  return m->g[y0][x0] * (1 - fx) * (1 - fy) + m->g[y0][x0 + 1] * fx * (1 - fy) +
         m->g[y0 + 1][x0] * (1 - fx) * fy + m->g[y0 + 1][x0 + 1] * fx * fy;
}
// Correlacao normalizada entre o miolo de `a` e `b` reamostrada em escala `e`
// e deslocada (dx, dy): 1 = a mesma imagem nesse enquadramento.
static float correlacao(const CbaMini *a, const CbaMini *b, float e, float dx, float dy) {
  double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
  int x, y, n = 0, ok;
  for (y = 4; y < MH - 4; y += 2)
    for (x = 6; x < MW - 6; x += 2) {
      float q = amostra(b, (x - MW / 2) * e + MW / 2 + dx, (y - MH / 2) * e + MH / 2 + dy, &ok), p;
      if (!ok) continue;
      p = a->g[y][x];
      sa += p; sb += q; saa += (double)p * p; sbb += (double)q * q; sab += (double)p * q; n++;
    }
  if (n < 80) return -1.0f;
  { double va = saa - sa * sa / n, vb = sbb - sb * sb / n, cv = sab - sa * sb / n;
    if (va <= 1e-6 || vb <= 1e-6) return -1.0f;
    return (float)(cv / sqrt(va * vb)); }
}
// A MESMA FOTO em outro upload: o TMDB guarda copias com outro recorte, outra
// compressao ou outro zoom (Ruptura: 0,89 a 0,96 entre copias; fotos diferentes
// da mesma serie ficam abaixo de 0,7). Procura o melhor enquadramento em
// escala de 0,5 a 1 nos dois sentidos e deslocamento de ate 1/4 da largura.
static int mesmaFoto(const CbaMini *a, const CbaMini *b) {
  static const float ESC[] = { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
  int i, dx, dy;
  for (i = 0; i < 6; i++)
    for (dx = -16; dx <= 16; dx += 2)
      for (dy = -8; dy <= 8; dy += 2)
        if (correlacao(a, b, ESC[i], (float)dx, (float)dy) >= CBARTES_PARECIDA ||
            correlacao(b, a, ESC[i], (float)dx, (float)dy) >= CBARTES_PARECIDA) return 1;
  return 0;
}

// So os backdrops sem idioma: iso_639_1 nulo e a foto sem letreiro. Sem
// repetir a mesma foto (nem a do hero), conferido pela miniatura.
static void publicar(const char *resp, const CbaPedido *q) {
  CbaImg v[64];
  // No heap: dois fios podem estar no ar quando se troca de titulo depressa.
  CbaMini *aceitos = (CbaMini *)malloc(sizeof(CbaMini) * (CBARTES_MAX + 1));
  CbaMini h;
  char lista[CBARTES_MAX][160];
  int n = 0, i, k, na = 0, nl = 0;
  const char *p = js_array(resp, NULL, "backdrops");
  while (p && n < 64) {
    const char *f = js_fim(p);
    char iso[8] = "";
    js_texto(p, f, "iso_639_1", iso, sizeof iso);
    memset(&v[n], 0, sizeof v[n]);
    js_texto(p, f, "file_path", v[n].fp, sizeof v[n].fp);
    v[n].nota = js_num(p, f, "vote_average", 0.0);
    if (!iso[0] && v[n].fp[0] == '/') n++;
    p = js_prox(f);
  }
  qsort(v, (size_t)n, sizeof v[0], cmpNota);
  if (!aceitos) return;
  if (baixarMini(q->hero, &aceitos[0])) na = 1;
  for (i = 0; i < n && nl < CBARTES_MAX; i++) {
    char mini[160];
    int igual = 0;
    if (q->ger != geracao) { free(aceitos); return; }   // outro titulo abriu: desiste
    snprintf(mini, sizeof mini, "https://image.tmdb.org/t/p/w92%s", v[i].fp);
    if (baixarMini(mini, &h)) {
      for (k = 0; k < na && !igual; k++) igual = mesmaFoto(&h, &aceitos[k]);
      if (igual) continue;
      if (na < CBARTES_MAX + 1) aceitos[na++] = h;
    }
    snprintf(lista[nl++], sizeof lista[0], "https://image.tmdb.org/t/p/w1280%s", v[i].fp);
  }
  pthread_mutex_lock(&trava);
  if (q->ger == geracao) {
    nUrl = nl;
    for (i = 0; i < nl; i++) memcpy(url[i], lista[i], sizeof url[0]);
    printf("[cbartes] %d fundos sem texto e sem repetir (%d candidatos)\n", nUrl, n);
  }
  pthread_mutex_unlock(&trava);
  free(aceitos);
}

static void *fio(void *arg) {
  CbaPedido *q = (CbaPedido *)arg;
  const char *chaveApi = desc_chave_tmdb_reserva();
  char api[512];
  char *resp;
  long id = q->tmdb;
  int serie = q->serie;
  if (!chaveApi || !chaveApi[0]) goto fim;
  if (id <= 0 && !strncmp(q->imdb, "tt", 2)) {
    const char *v;
    snprintf(api, sizeof api,
             "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id",
             q->imdb, chaveApi);
    resp = rede_baixar(api, 8);
    if (!resp) goto fim;
    v = js_array(resp, NULL, serie ? "tv_results" : "movie_results");
    if (!v) { v = js_array(resp, NULL, serie ? "movie_results" : "tv_results"); if (v) serie = !serie; }
    if (v) id = (long)js_num(v, js_fim(v), "id", 0.0);
    free(resp);
  }
  if (id <= 0) goto fim;
  snprintf(api, sizeof api, "https://api.themoviedb.org/3/%s/%ld/images?api_key=%s",
           serie ? "tv" : "movie", id, chaveApi);
  resp = rede_baixar(api, 8);
  if (!resp) goto fim;
  publicar(resp, q);
  free(resp);
fim:
  pthread_mutex_lock(&trava);
  if (q->ger == geracao) buscando = 0;
  pthread_mutex_unlock(&trava);
  free(q);
  return NULL;
}

void cbartes_pedir(const CatItem *item, const char *hero) {
  char chave[48], tt[32] = "";
  size_t i = 0;
  CbaPedido *q;
  if (!item) return;
  if (!strncmp(item->imdb, "tt", 2))
    while (item->imdb[i] && item->imdb[i] != ':' && i + 1 < sizeof tt) { tt[i] = item->imdb[i]; i++; }
  tt[i] = 0;
  snprintf(chave, sizeof chave, "%s|%ld", tt, item->tmdb);
  if (!tt[0] && item->tmdb <= 0) return;
  pthread_mutex_lock(&trava);
  if (!strcmp(chave, chaveAtual)) { pthread_mutex_unlock(&trava); return; }
  snprintf(chaveAtual, sizeof chaveAtual, "%s", chave);
  geracao++;
  nUrl = 0;
  buscando = 0;
  q = (CbaPedido *)calloc(1, sizeof *q);
  if (q) {
    pthread_t f;
    q->ger = geracao;
    snprintf(q->imdb, sizeof q->imdb, "%s", tt);
    q->tmdb = item->tmdb;
    q->serie = !strcmp(item->tipo, "series");
    snprintf(q->hero, sizeof q->hero, "%s", hero ? hero : "");
    buscando = 1;
    if (pthread_create(&f, NULL, fio, q) == 0) pthread_detach(f);
    else { buscando = 0; free(q); }
  }
  pthread_mutex_unlock(&trava);
}

int cbartes_n(void) {
  int n;
  pthread_mutex_lock(&trava);
  n = nUrl;
  pthread_mutex_unlock(&trava);
  return n;
}

// As URLs so mudam na troca de titulo (geracao nova zera nUrl antes): o
// ponteiro devolvido vale ate o proximo cbartes_pedir de outro titulo.
const char *cbartes_url(int i) {
  const char *u = NULL;
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nUrl) u = url[i];
  pthread_mutex_unlock(&trava);
  return u;
}

int cbartes_buscando(void) {
  int b;
  pthread_mutex_lock(&trava);
  b = buscando;
  pthread_mutex_unlock(&trava);
  return b;
}

#ifdef NV_SHOT_HOOKS
void cbartes_shot(const CatItem *item, const char *const *urls, int n) {
  size_t i = 0;
  char tt[32] = "";
  if (!strncmp(item->imdb, "tt", 2))
    while (item->imdb[i] && item->imdb[i] != ':' && i + 1 < sizeof tt) { tt[i] = item->imdb[i]; i++; }
  tt[i] = 0;
  pthread_mutex_lock(&trava);
  snprintf(chaveAtual, sizeof chaveAtual, "%s|%ld", tt, item->tmdb);
  geracao++; buscando = 0;
  nUrl = n < CBARTES_MAX ? n : CBARTES_MAX;
  for (int k = 0; k < nUrl; k++) snprintf(url[k], sizeof url[k], "%s", urls[k]);
  pthread_mutex_unlock(&trava);
}
#endif
