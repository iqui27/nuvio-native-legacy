// O PEDIDO VIRA RESPOSTA. Ver sensepeca.h.
//
// Uma ou duas idas ao TMDB na maioria dos casos (append_to_response junta o resto).
// O que depende de uma ida a mais (duracao de cada filme, IMDb de cada cartaz) so sai
// enquanto ha prazo; sem ela o campo fica vazio, e quem desenha o omite.
#include "sensepeca.h"
#include "descoberta.h"
#include "idioma.h"
#include "js.h"
#include "rede.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O teste liga este modulo sozinho; no app os tres existem sempre.
extern __attribute__((weak)) int vistoep_estado(const char *imdb, int temporada, int episodio);
extern __attribute__((weak)) int vistoep_conhecido(const char *imdb);
extern __attribute__((weak)) int cat_historico_estado_id(const char *imdb, const char *tipo);

#define TMDB "https://api.themoviedb.org/3"
#define IMG(t) "https://image.tmdb.org/t/p/" t
#define SEP "  \xc2\xb7  "
#define PONTO " \xc2\xb7 "
#define MAXCRED 400
#define COPIA(d, s) snprintf(d, sizeof d, "%s", s)

char *(*sensepeca_teste_baixar)(const char *caminho);

// ---- rede e texto --------------------------------------------------------------
static int resta(const PecaAmbiente *a) { return a->resta ? a->resta(a->u) : 60000; }
static char *baixar(const PecaAmbiente *a, const char *cam) {
  char url[900];
  const char *k;
  int ms = resta(a);
  if (ms < 250) return NULL;
  if (sensepeca_teste_baixar) { char *t = sensepeca_teste_baixar(cam); if (!t && a->falhas) ++*a->falhas; return t; }
  k = desc_chave_tmdb();
  if (!k || !k[0]) return NULL;
  snprintf(url, sizeof url, TMDB "%s%sapi_key=%s&language=%s", cam, strchr(cam, '?') ? "&" : "?", k, desc_tmdb_idioma());
  { char *r = rede_baixar(url, ms > 5000 ? 5 : (ms + 999) / 1000); if (!r && a->falhas) ++*a->falhas; return r; }
}
static void codificar(const char *s, char *d, size_t n) {
  size_t z = 0;
  for (const unsigned char *c = (const unsigned char *)s; *c && z + 4 < n; c++) {
    if (isalnum(*c) && *c < 0x80) d[z++] = (char)*c;
    else if (*c == ' ') d[z++] = '+';
    else z += (size_t)snprintf(d + z, 4, "%%%02X", *c);
  }
  d[z] = 0;
}
// Minusculas sem acento, so letras, numeros e um espaco: para comparar nomes.
static void plano(const char *s, char *d, size_t n) {
  static const char L1[] = "aaaaaaaceeeeiiiidnooooo ouuuuyts";
  const unsigned char *p = (const unsigned char *)s;
  size_t z = 0;
  while (*p && z + 5 < n) {
    if (*p < 0x80) {
      if (isalnum(*p)) d[z++] = (char)tolower(*p);
      else if (*p != '\'' && z && d[z - 1] != ' ') d[z++] = ' ';
      p++;
    } else if (*p == 0xC3 && p[1]) { char c = L1[p[1] & 0x1F]; if (c != ' ') d[z++] = c; p += 2; }
    else if (*p == 0xE2 && p[1] && p[2]) { if (p[2] != 0x99 && z && d[z - 1] != ' ') d[z++] = ' '; p += 3; }
    else d[z++] = (char)*p++;
  }
  while (z && d[z - 1] == ' ') z--;
  d[z] = 0;
}
static const char *semArtigo(const char *s) {
  static const char *const A[] = { "the ", "o ", "a ", "os ", "as ", "el ", "la ", "le ", "les ", "il ", "die ", "der ", "das ", NULL };
  for (int i = 0; A[i]; i++) if (!strncmp(s, A[i], strlen(A[i])) && s[strlen(A[i])]) return s + strlen(A[i]);
  return s;
}
static int nomeCasa(const char *cand, const char *pedido) {   // 100 igual, 95 sem artigo, 75 comeca, 45 contem palavra, 0
  char a[200], b[200];
  const char *x, *y, *p;
  size_t n;
  plano(cand, a, sizeof a); plano(pedido, b, sizeof b);
  if (!a[0] || !b[0]) return 0;
  if (!strcmp(a, b)) return 100;
  x = semArtigo(a); y = semArtigo(b); n = strlen(y);
  if (!strcmp(x, y)) return 95;
  if (!strncmp(x, y, n) && x[n] == ' ') return 75;
  for (p = x; (p = strstr(p, y)) != NULL; p++) if ((p == x || p[-1] == ' ') && (!p[n] || p[n] == ' ')) return 45;
  return 0;
}
static void juntar(char *d, size_t n, const char *s) {
  size_t z = strlen(d);
  if (!s || !s[0]) return;
  snprintf(d + z, n - z, "%s%s", z ? PONTO : "", s);
}
static int numRaiz(const char *p, const char *f, const char *chave) {
  const char *v = js_valor_raiz_em(p, f, chave);
  return v ? atoi(v) : 0;
}
static double realRaiz(const char *p, const char *f, const char *chave) {
  const char *v = js_valor_raiz_em(p, f, chave);
  return v ? atof(v) : 0.0;
}
static void imagem(const char *p, const char *f, const char *chave, const char *base, char *d, size_t n) {
  char c[96] = "";
  d[0] = 0;
  if (js_texto_raiz_em(p, f, chave, c, sizeof c) && c[0] == '/') snprintf(d, n, "%s%s", base, c);
}
static char virgula(void) {
  const char *i = desc_tmdb_idioma();
  return !strncmp(i, "en", 2) || !strncmp(i, "ja", 2) || !strncmp(i, "zh", 2) || !strncmp(i, "ko", 2) ||
         !strncmp(i, "he", 2) || !strncmp(i, "ar", 2) ? '.' : ',';
}
static void notaTxt(int n10, char *d, size_t n) {
  if (n10 <= 0) d[0] = 0;
  else if (n10 % 10 == 0 && n10 >= 100) snprintf(d, n, "10");
  else snprintf(d, n, "%d%c%d", n10 / 10, virgula(), n10 % 10);
}
static void duraTxt(int min, char *d, size_t n) {
  if (min <= 0) d[0] = 0;
  else if (min < 60) snprintf(d, n, i18n("%d min"), min);
  else if (min % 60) snprintf(d, n, i18n("%d h %02d"), min / 60, min % 60);
  else snprintf(d, n, i18n("%d h"), min / 60);
}
static const char *temporadaTxt(int t, char *d, size_t n) {
  static const char *const O[10] = { "primeira temporada", "segunda temporada", "terceira temporada", "quarta temporada",
    "quinta temporada", "sexta temporada", "sétima temporada", "oitava temporada", "nona temporada", "décima temporada" };
  if (t >= 1 && t <= 10) snprintf(d, n, "%s", i18n(O[t - 1]));
  else snprintf(d, n, i18n("temporada %d"), t);
  return d;
}
static const char *quantos(int q, char *d, size_t n) {   // "tres" ou "12"
  static const char *const Q[10] = { "zero", "um", "dois", "três", "quatro", "cinco", "seis", "sete", "oito", "nove" };
  if (q >= 2 && q <= 9) snprintf(d, n, "%s", i18n(Q[q])); else snprintf(d, n, "%d", q);
  return d;
}

// ---- datas ---------------------------------------------------------------------
static long dias(int a, int m, int d) {   // dias civis
  long e; unsigned ae, da, aa;
  a -= m <= 2; e = (a >= 0 ? a : a - 399) / 400; ae = (unsigned)(a - e * 400);
  da = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1); aa = ae * 365 + ae / 4 - ae / 100 + da;
  return e * 146097L + (long)aa - 719468L;
}
static int iso(const char *s, int *a, int *m, int *d) { return s && strlen(s) >= 10 && sscanf(s, "%4d-%2d-%2d", a, m, d) == 3 && *m >= 1 && *m <= 12; }
int sensepeca_dias_entre(const char *de, const char *ate) {
  int a, m, d, b, n, e;
  if (!iso(de, &a, &m, &d) || !iso(ate, &b, &n, &e)) return -99999;
  return (int)(dias(b, n, e) - dias(a, m, d));
}
void sensepeca_somar_dias(const char *s, int mais, char *dst, size_t n) {
  int a, m, d;
  long z, era; unsigned doe, yoe, doy, mp;
  dst[0] = 0;
  if (!iso(s, &a, &m, &d)) return;
  z = dias(a, m, d) + mais + 719468L;
  era = (z >= 0 ? z : z - 146096) / 146097; doe = (unsigned)(z - era * 146097);
  yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; doy = doe - (365 * yoe + yoe / 4 - yoe / 100); mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9); a = (int)(yoe + era * 400) + (m <= 2);
  snprintf(dst, n, "%04d-%02u-%02u", a, (unsigned)m % 100u, (unsigned)d % 100u);
}
static const char *diaSemana(const char *s) {
  static const char *const D[7] = { "Domingo", "Segunda-feira", "Terça-feira", "Quarta-feira", "Quinta-feira", "Sexta-feira", "Sábado" };
  int a, m, d;
  if (!iso(s, &a, &m, &d)) return "";
  return i18n(D[(int)(((dias(a, m, d) + 4) % 7 + 7) % 7)]);
}
// Dia e mes; o ano so quando nao e o corrente.
static void dataTxt(const char *s, char *d, size_t n) { desc_data_extenso(s, d, n); }

// O nome que cabe numa frase: "Forrest Gump: O Contador de Historias" -> "Forrest Gump".
static const char *curto(const char *nome, char *d, size_t n) {
  const char *p;
  snprintf(d, n, "%s", nome);
  if (strlen(nome) <= 26) return d;
  if ((p = strstr(nome, " - ")) == NULL || p - nome < 6) p = strstr(nome, ": ");
  if (p && p - nome >= 6 && (size_t)(p - nome) < n) d[p - nome] = 0;
  return d;
}

// ---- botoes e itens ------------------------------------------------------------
static void botao(PecaResposta *o, int ac, const char *rot, const char *ic) {
  if (o->nBot >= 3) return;
  o->bot[o->nBot].acao = ac;
  COPIA(o->bot[o->nBot].rot, rot);
  o->bot[o->nBot++].icone = ic;
}
static void botaoVer(PecaResposta *o) {
  char b[48], c[200];
  snprintf(c, sizeof c, i18n("Ver %s"), o->cena.nome);
  if (strlen(c) > 26) snprintf(b, sizeof b, "%s", i18n("Ver página"));
  else COPIA(b, c);
  botao(o, PCA_PAGINA, b, "aj_info");
}

typedef struct { long id; int tv, votos, nota, ano, casa; float pop, placar; char nome[120], data[12], poster[160], fundo[160]; } Tit;
static int lerTit(const char *p, const char *f, int tv, Tit *t) {
  memset(t, 0, sizeof *t);
  t->id = (long)realRaiz(p, f, "id");
  t->tv = tv;
  if (!js_texto_raiz_em(p, f, tv ? "name" : "title", t->nome, sizeof t->nome)) return 0;
  js_texto_raiz_em(p, f, tv ? "first_air_date" : "release_date", t->data, sizeof t->data);
  t->ano = atoi(t->data);
  t->votos = numRaiz(p, f, "vote_count");
  t->nota = (int)(realRaiz(p, f, "vote_average") * 10.0 + 0.5);
  t->pop = (float)realRaiz(p, f, "popularity");
  imagem(p, f, "poster_path", IMG("w342"), t->poster, sizeof t->poster);
  imagem(p, f, "backdrop_path", IMG("w1280"), t->fundo, sizeof t->fundo);
  return t->id > 0;
}
static void itemDe(const Tit *t, PecaItem *i) {
  memset(i, 0, sizeof *i);
  i->tipo = t->tv ? PI_SERIE : PI_FILME;
  i->tmdb = t->id; i->ano = t->ano;
  COPIA(i->nome, t->nome); COPIA(i->img, t->poster); COPIA(i->fundo, t->fundo);
}
// A obra da pergunta. `midia` inclina a escolha; `firme` recusa quem so parece; `fama` = quanto pesam os
// votos (na ordem de uma saga vale a famosa, nao o filme antigo que tem so o nome dela).
static int acharObraPeso(const PecaAmbiente *a, const char *nome, int midia, int firme, float fama, Tit *out) {
  char enc[300], cam[400], *b;
  const char *p;
  float melhor = -1.0f;
  codificar(nome, enc, sizeof enc);
  snprintf(cam, sizeof cam, "/search/multi?include_adult=false&query=%s", enc);
  b = baixar(a, cam);
  if (!b) return -1;
  for (p = js_array(b, NULL, "results"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    char tipo[12] = "", orig[160] = "";
    Tit t;
    int c, k;
    js_texto_raiz_em(p, f, "media_type", tipo, sizeof tipo);
    if (strcmp(tipo, "tv") && strcmp(tipo, "movie")) continue;
    if (!lerTit(p, f, tipo[0] == 't', &t)) continue;
    js_texto_raiz_em(p, f, t.tv ? "original_name" : "original_title", orig, sizeof orig);
    c = nomeCasa(t.nome, nome); k = nomeCasa(orig, nome);
    t.casa = c > k ? c : k;
    // Sem parecer com o pedido, so vale obra muito conhecida (o TMDB casou por outro titulo).
    if (firme ? t.casa < 95 : t.casa < 45 && t.votos < 500) continue;
    t.placar = (float)(t.casa ? t.casa : 20) + fama * log10f(1.0f + (float)t.votos) + (midia && (midia == PMID_SERIE) == t.tv ? 25.0f : 0.0f);
    if (t.placar > melhor) { melhor = t.placar; *out = t; }
  }
  free(b);
  return melhor >= 0.0f;
}
static int acharObra(const PecaAmbiente *a, const char *nome, int midia, int firme, Tit *out) { return acharObraPeso(a, nome, midia, firme, 12.0f, out); }

typedef struct { long id; float pop; char nome[96], foto[160], obra[96]; long tit; int titTv; } Pes;
static int acharPessoas(const PecaAmbiente *a, const char *nome, Pes *v, int max) {
  char enc[300], cam[400], *b;
  int n = 0;
  codificar(nome, enc, sizeof enc);
  snprintf(cam, sizeof cam, "/search/person?include_adult=false&query=%s", enc);
  b = baixar(a, cam);
  if (!b) return -1;
  for (const char *p = js_array(b, NULL, "results"); p && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *k;
    Pes *e = &v[n];
    memset(e, 0, sizeof *e);
    if (!js_texto_raiz_em(p, f, "name", e->nome, sizeof e->nome) || !nomeCasa(e->nome, nome)) continue;
    e->id = (long)realRaiz(p, f, "id");
    e->pop = (float)realRaiz(p, f, "popularity");
    imagem(p, f, "profile_path", IMG("w342"), e->foto, sizeof e->foto);
    for (k = js_array(p, f, "known_for"); k; k = js_prox(js_fim(k))) {
      const char *kf = js_fim(k);
      char mt[12] = "";
      js_texto_raiz_em(k, kf, "media_type", mt, sizeof mt);
      if (!js_texto_raiz_em(k, kf, mt[0] == 't' ? "name" : "title", e->obra, sizeof e->obra)) continue;
      e->tit = (long)realRaiz(k, kf, "id"); e->titTv = mt[0] == 't';
      break;
    }
    if (e->id > 0) n++;
  }
  free(b);
  return n;
}
static int cmpPop(const void *x, const void *y) { float d = ((const Pes *)y)->pop - ((const Pes *)x)->pop; return d > 0 ? 1 : d < 0 ? -1 : 0; }
// 1 = uma pessoa clara em v[0]; 2 = varias com o mesmo nome (n em *nv); 0 = ninguem; -1 = sem rede.
static int acharPessoa(const PecaAmbiente *a, const PecaPedido *q, const char *nome, Pes *v, int *nv) {
  char p[100];
  int n = acharPessoas(a, nome, v, 12), i, m = 0, so1;
  *nv = 0;
  if (n < 0) return -1;
  if (!n) return 0;
  plano(nome, p, sizeof p);
  so1 = !strchr(p, ' ');
  qsort(v, (size_t)n, sizeof *v, cmpPop);
  if (!so1) {   // nome e sobrenome: o mais conhecido com o nome igual
    for (i = 0; i < n; i++) if (nomeCasa(v[i].nome, nome) >= 95) { v[0] = v[i]; *nv = 1; return 1; }
    if (q->fraco) return 0;
    *nv = 1;
    return 1;
  }
  // Uma palavra so: vale quem tem ao menos um quarto da fama do primeiro.
  for (i = 0; i < n; i++) if (v[i].foto[0] && v[i].pop >= 0.25f * v[0].pop) v[m++] = v[i];
  if (!m) return 0;
  *nv = m;
  if (q->fraco && v[0].pop < 1.0f) return 0;
  return m == 1 ? 1 : 2;
}

typedef struct { Tit t; char pers[96]; int ordem, dir, cri, rot, mus, eps, lixo; } Cred;
static int cmpNota(const void *x, const void *y) { const Cred *a = x, *b = y; return a->t.nota != b->t.nota ? b->t.nota - a->t.nota : b->t.votos - a->t.votos; }
static int cmpVotos(const void *x, const void *y) { return ((const Cred *)y)->t.votos - ((const Cred *)x)->t.votos; }
static int cmpNovo(const void *x, const void *y) { return strcmp(((const Cred *)y)->t.data, ((const Cred *)x)->t.data); }
static int cmpVelho(const void *x, const void *y) { return strcmp(((const Cred *)x)->t.data, ((const Cred *)y)->t.data); }
static int temGenero(const char *p, const char *f, int id) {
  const char *g = js_valor_raiz_em(p, f, "genre_ids"), *e;
  if (!g || *g != '[') return 0;
  for (e = js_fim(g); g < e; g++) if ((*g == '[' || *g == ',' || *g == ' ') && atoi(g + 1) == id) return 1;
  return 0;
}
static int generoFora(const char *p, const char *f) {   // conversa, noticia e reality
  const char *g = js_valor_raiz_em(p, f, "genre_ids"), *e;
  if (!g || *g != '[') return 0;
  for (e = js_fim(g); g < e; g++) if (!strncmp(g, "10767", 5) || !strncmp(g, "10763", 5) || !strncmp(g, "10764", 5)) return 1;
  return 0;
}
static int lerCreditos(const char *b, Cred *v, int max) {
  static const char *const K[2] = { "cast", "crew" };
  int n = 0;
  for (int k = 0; k < 2; k++)
    for (const char *p = js_array(b, NULL, K[k]); p && n < max; p = js_prox(js_fim(p))) {
      const char *f = js_fim(p);
      char mt[8] = "", job[40] = "", pl[96];
      Cred c;
      int i;
      memset(&c, 0, sizeof c);
      js_texto_raiz_em(p, f, "media_type", mt, sizeof mt);
      if (!lerTit(p, f, mt[0] == 't', &c.t)) continue;
      js_texto_raiz_em(p, f, "character", c.pers, sizeof c.pers);
      { char *z = strstr(c.pers, " (voice)"); if (z) *z = 0; if ((z = strstr(c.pers, " / "))) *z = 0; }
      c.ordem = k ? 99 : numRaiz(p, f, "order");
      c.eps = numRaiz(p, f, "episode_count");
      if (k) {
        js_texto_raiz_em(p, f, "job", job, sizeof job);
        c.cri = !strcmp(job, "Creator");
        c.dir = c.cri || !strcmp(job, "Director");
        c.rot = !strcmp(job, "Writer") || !strcmp(job, "Screenplay") || !strcmp(job, "Story");
        c.mus = !strcmp(job, "Original Music Composer") || !strcmp(job, "Music");
        if (!c.dir && !c.rot && !c.mus) continue;
      }
      plano(c.pers, pl, sizeof pl);
      c.lixo = generoFora(p, f) || (!k && ((!strncmp(pl, "narrator", 8) && temGenero(p, f, 99)) || !strncmp(pl, "self", 4) || !strncmp(pl, "himself", 7) || !strncmp(pl, "herself", 7) || strstr(pl, "uncredited") || strstr(pl, "archive")));
      for (i = 0; i < n; i++) if (v[i].t.id == c.t.id && v[i].t.tv == c.t.tv) break;
      if (i < n) {
        if (k && v[i].lixo) v[i].ordem = 99;   // a ponta sem credito nao vira papel porque ele tambem dirigiu
        v[i].cri |= c.cri; v[i].dir |= c.dir; v[i].rot |= c.rot; v[i].mus |= c.mus; if (!c.lixo) v[i].lixo = 0;
        continue;
      }
      v[n++] = c;
    }
  return n;
}
static Cred *creditosDe(const PecaAmbiente *a, long id, int *n) {
  char cam[80], *b;
  Cred *v;
  *n = 0;
  snprintf(cam, sizeof cam, "/person/%ld/combined_credits", id);
  b = baixar(a, cam);
  if (!b) return NULL;
  v = calloc(MAXCRED, sizeof *v);
  if (v) *n = lerCreditos(b, v, MAXCRED);
  free(b);
  return v;
}
enum { PAPEL_QUALQUER = 0, PAPEL_ATUA, PAPEL_DIR, PAPEL_ROT, PAPEL_MUS };
static int serve(const Cred *c, int papel) {
  if (c->lixo) return 0;
  if (c->t.tv && c->eps < 3) return 0;   // participacao num episodio nao e "serie dele"
  switch (papel) {
    case PAPEL_ATUA: return c->ordem < 99;
    case PAPEL_DIR: return c->dir; case PAPEL_ROT: return c->rot; case PAPEL_MUS: return c->mus;
    default: return c->t.tv ? c->cri || c->ordem < 99 : c->dir || c->ordem < 20;   // dirigir episodios nao faz a serie ser dele
  }
}
// Os titulos que valem, ja em ordem. Nota so com votos que a sustentem.
static int escolher(Cred *v, int n, int papel, int midia, int ordem, const char *hoje, long fora) {
  static const int PISO[] = { 1000, 300, 50, 0 };
  int m = 0, i, k, piso = 0, saiu;
  for (i = 0; i < n; i++) {
    if (!serve(&v[i], papel) || (midia && (midia == PMID_SERIE) != v[i].t.tv) || v[i].t.id == fora) continue;
    saiu = strlen(v[i].t.data) == 10 && strcmp(v[i].t.data, hoje) <= 0;
    if (!saiu) continue;
    v[m++] = v[i];
  }
  if (ordem == PORD_NOTA) {
    for (k = 0; k < 4; k++) {
      int q = 0;
      for (i = 0; i < m; i++) q += v[i].t.votos >= PISO[k];
      piso = PISO[k];
      if (q >= 6 || q == m) break;
    }
    for (i = k = 0; i < m; i++) if (v[i].t.votos >= piso) v[k++] = v[i];
    m = k;
  }
  if (m > 1) qsort(v, (size_t)m, sizeof *v, ordem == PORD_NOTA ? cmpNota : ordem == PORD_RECENTE ? cmpNovo : ordem == PORD_ANTIGO ? cmpVelho : cmpVotos);
  return m;
}
static void imdbDe(const PecaAmbiente *a, PecaItem *i) {
  char cam[80], *b;
  if (i->imdb[0]) return;
  snprintf(cam, sizeof cam, "/%s/%ld/external_ids", i->tipo == PI_SERIE ? "tv" : "movie", i->tmdb);
  if ((b = baixar(a, cam))) { js_texto(b, NULL, "imdb_id", i->imdb, sizeof i->imdb); free(b); }
}
static int filmeMin(const PecaAmbiente *a, PecaItem *i) {
  char cam[80], *b;
  int m = 0;
  snprintf(cam, sizeof cam, "/movie/%ld", i->tmdb);
  if (i->tipo == PI_FILME && (b = baixar(a, cam))) { m = numRaiz(b, NULL, "runtime"); js_texto_raiz(b, "imdb_id", i->imdb, sizeof i->imdb); free(b); }
  return m;
}
static void anoNota(const Tit *t, char *d, size_t n) {
  char k[8];
  d[0] = 0;
  if (t->ano) snprintf(d, n, "%d", t->ano);
  notaTxt(t->nota, k, sizeof k);
  juntar(d, n, k);
}
static void pessoaCena(PecaResposta *o, const Pes *p) {
  o->cena.tipo = PI_PESSOA; o->cena.tmdb = p->id;
  COPIA(o->cena.nome, p->nome); COPIA(o->cena.img, p->foto);
  o->cena.tituloTmdb = p->tit; o->cena.tituloSerie = p->titTv;
}
static void tituloCena(PecaResposta *o, const Tit *t) { itemDe(t, &o->cena); }

// ---- pessoas -------------------------------------------------------------------
static int qualPessoa(const PecaPedido *q, const Pes *v, int n, PecaResposta *o) {
  char quem[sizeof q->pessoa];
  o->tipo = PCT_LINHAS;
  COPIA(quem, q->pessoa); sensepeca_maiuscula(quem, 1);
  snprintf(o->linha, sizeof o->linha, i18n("Qual %s?"), quem);
  COPIA(o->apoio, i18n(q->midia == PMID_FILME ? "Escolha uma pessoa para ver os filmes." : "Escolha uma pessoa para ver a resposta."));
  for (int i = 0; i < n && i < 4; i++) {
    PecaItem *e = &o->item[o->nItens++];
    e->tipo = PI_PESSOA; e->tmdb = v[i].id; e->tituloTmdb = v[i].tit; e->tituloSerie = v[i].titTv;
    COPIA(e->nome, v[i].nome); COPIA(e->sub, v[i].obra); COPIA(e->img, v[i].foto);
  }
  return 1;
}
static int achar1(const PecaPedido *q, const PecaAmbiente *a, const char *nome, Pes *v, PecaResposta *o, int *fim) {
  int n = 0, r;
  *fim = 0;
  if (q->pessoaId && nome == q->pessoa) {
    memset(v, 0, sizeof *v);
    v[0].id = q->pessoaId; COPIA(v[0].nome, nome);
    if (acharPessoas(a, nome, v + 1, 11) > 0)
      for (int i = 1; i < 12; i++) if (v[i].id == q->pessoaId) { v[0] = v[i]; break; }
    return 1;
  }
  r = acharPessoa(a, q, nome, v, &n);
  if (r == 1) return 1;
  *fim = r == 2 ? qualPessoa(q, v, n, o) : 0;
  if (r == 0 && !q->fraco) {
    o->tipo = PCT_LINHAS;
    snprintf(o->linha, sizeof o->linha, i18n("Não achei %s"), nome);
    COPIA(o->apoio, i18n("Confira o nome e tente de novo."));
    *fim = 1;
  }
  return 0;
}
static void nomeTitulos(char *d, size_t n, const PecaPedido *q) {
  snprintf(d, n, "%s", i18n(q->midia == PMID_SERIE ? "Séries" : q->midia == PMID_FILME ? "Filmes" : "Títulos"));
}
static int filmes(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Pes *v = calloc(24, sizeof *v), *w;
  char n0[120], n1[120], n2[120];
  Cred *c = NULL, *d = NULL;
  int nc = 0, nd = 0, m, i, fim = 0, ok = 0, par = q->pessoa2[0] != 0, fileira = q->quer == PQ_FILEIRA;

  if (!v) return 0;
  w = v + 12;
  if (!achar1(q, a, q->pessoa, v, o, &fim)) { free(v); return fim; }
  if (par && !achar1(q, a, q->pessoa2, w, o, &fim)) { free(v); return fim; }
  c = creditosDe(a, v->id, &nc);
  if (!c) { free(v); return 0; }
  if (par) {
    d = creditosDe(a, w->id, &nd);
    if (!d) goto fora;
    for (i = m = 0; i < nc; i++) {
      int k;
      for (k = 0; k < nd && !(d[k].t.id == c[i].t.id && d[k].t.tv == c[i].t.tv && !d[k].lixo); k++) {}
      if (k < nd) c[m++] = c[i];
    }
    nc = m;
  }
  m = escolher(c, nc, PAPEL_QUALQUER, q->midia, par && q->ordem == PORD_NOTA ? 9 : q->ordem, a->hoje, 0);
  pessoaCena(o, v);
  COPIA(o->past[0].rot, v->nome); COPIA(o->past[0].foto, v->foto);
  o->nPast = 1;
  if (par) {
    snprintf(o->past[0].sem, sizeof o->past[0].sem, i18n("filmes com %s"), w->nome);
    COPIA(o->past[1].rot, w->nome); COPIA(o->past[1].foto, w->foto);
    snprintf(o->past[1].sem, sizeof o->past[1].sem, i18n("filmes com %s"), v->nome);
    o->nPast = 2;
  } else if (q->midia && !fileira) {
    nomeTitulos(o->past[1].rot, sizeof o->past[1].rot, q);
    snprintf(o->past[1].sem, sizeof o->past[1].sem, i18n("títulos com %s"), v->nome);
    o->nPast = 2;
  }
  for (i = 0; i < m && o->nItens < PC_ITENS; i++) {
    PecaItem *e = &o->item[o->nItens];
    itemDe(&c[i].t, e);
    if (!e->img[0]) continue;
    if (q->naoVistos || (fileira && resta(a) > 1500)) imdbDe(a, e);
    if (q->naoVistos && e->imdb[0] &&
        ((cat_historico_estado_id && cat_historico_estado_id(e->imdb, c[i].t.tv ? "series" : "movie") == 1) )) continue;
    anoNota(&c[i].t, e->sub, sizeof e->sub);
    o->nItens++;
  }
  if (q->naoVistos) {
    COPIA(o->past[o->nPast].rot, i18n("Não vi"));
    snprintf(o->past[o->nPast].sem, sizeof o->past[0].sem, i18n(q->midia == PMID_SERIE ? "séries com %s" : "filmes com %s"), v->nome);
    o->nPast++;
  }
  ok = 1;
  if (!o->nItens) {
    o->tipo = PCT_LINHAS;
    if (par) { COPIA(o->linha, i18n("Nenhum título com os dois")); snprintf(o->apoio, sizeof o->apoio, i18n("%s e %s não aparecem juntos."), v->nome, w->nome); }
    else if (q->naoVistos && m) { COPIA(o->linha, i18n("Você já viu todos")); snprintf(o->apoio, sizeof o->apoio, i18n("Não falta nenhum título de %s."), v->nome); }
    else { snprintf(o->linha, sizeof o->linha, i18n("Não achei títulos de %s"), v->nome); COPIA(o->apoio, i18n("Tente ver a filmografia completa.")); }
    botao(o, PCA_FILMOGRAFIA, i18n("Ver filmografia"), "aj_film");
    goto fora;
  }
  if (fileira) {
    o->tipo = PCT_FILEIRA;
    o->nPast = 0;
    snprintf(o->fileira, sizeof o->fileira, i18n(q->ordem == PORD_RECENTE ? "Recentes de %s" : "Melhores de %s"), v->nome);
    goto fora;   // a linha e os botoes saem depois de criar, no fio principal
  }
  o->tipo = PCT_CARTAZES;
  curto(o->item[0].nome, n0, sizeof n0);
  if (o->nItens > 1) curto(o->item[1].nome, n1, sizeof n1);
  if (o->nItens > 2) curto(o->item[2].nome, n2, sizeof n2);
  if (par) {
    char n[24];
    if (o->nItens == 1) COPIA(o->linha, n0);
    else if (o->nItens == 2) snprintf(o->linha, sizeof o->linha, i18n("%s e %s"), n0, n1);
    else snprintf(o->linha, sizeof o->linha, i18n("%s e mais %s"), n0, quantos(o->nItens - 1, n, sizeof n));
    COPIA(o->apoio, i18n(o->nItens == 1 ? "É o único título com os dois." : "Os dois estão em todos."));
    for (i = 0; i < o->nItens && i < 3 && resta(a) > 900; i++) {
      char t[24]; int min = filmeMin(a, &o->item[i]);
      duraTxt(min, t, sizeof t);
      if (!t[0]) continue;
      snprintf(o->item[i].sub, sizeof o->item[i].sub, "%d", o->item[i].ano);
      juntar(o->item[i].sub, sizeof o->item[i].sub, t);
    }
    botao(o, PCA_FILEIRA, i18n("Criar fileira"), "aj_rows-3");
    if (o->nItens > 1) botao(o, PCA_COMPARAR, i18n("Comparar"), "aj_scale");
    goto fora;
  }
  if (q->naoVistos) snprintf(o->linha, sizeof o->linha, i18n("Comece por %s"), n0);
  else if (q->ordem == PORD_RECENTE) snprintf(o->linha, sizeof o->linha, i18n("%s é o mais recente"), n0);
  else if (q->ordem == PORD_ANTIGO) snprintf(o->linha, sizeof o->linha, i18n("%s foi o primeiro"), n0);
  else snprintf(o->linha, sizeof o->linha, i18n("%s tem a maior nota"), n0);
  if (o->nItens >= 3) snprintf(o->apoio, sizeof o->apoio, i18n("Depois vêm %s e %s."), n1, n2);
  else if (o->nItens == 2) snprintf(o->apoio, sizeof o->apoio, i18n("Depois vem %s."), n1);
  botao(o, PCA_FILMOGRAFIA, i18n("Ver todos"), "aj_layout-grid");
  botao(o, PCA_FILEIRA, i18n("Criar fileira"), "aj_rows-3");
  botao(o, PCA_ORDEM, i18n(q->ordem == PORD_NOTA ? "Mais recentes" : "Maior nota"), "aj_arrow-up-down");
fora:

  free(c); free(d); free(v);
  return ok;
}
static int pessoaTitulos(const PecaAmbiente *a, PecaResposta *o, const Pes *p, int papel, long fora) {
  int n = 0, m, i;
  Cred *c = creditosDe(a, p->id, &n);
  if (!c) return 0;
  m = escolher(c, n, papel, 0, 9, a->hoje, fora);   // 9 = pelos votos: os mais conhecidos
  for (i = 0; i < m && o->nItens < 3; i++) {
    PecaItem *e = &o->item[o->nItens++];
    itemDe(&c[i].t, e);
    snprintf(e->sub, sizeof e->sub, "%d", c[i].t.ano);
    if (papel != PAPEL_DIR && papel != PAPEL_ROT && papel != PAPEL_MUS) juntar(e->sub, sizeof e->sub, c[i].pers);
  }
  if (o->nItens && !o->cena.tituloTmdb) { o->cena.tituloTmdb = o->item[0].tmdb; o->cena.tituloSerie = o->item[0].tipo == PI_SERIE; }
  free(c);
  return o->nItens;
}
static void pessoaBotoes(PecaResposta *o) {
  botao(o, PCA_FILMOGRAFIA, i18n("Ver filmografia"), "aj_film");
  botao(o, PCA_FILEIRA, i18n("Criar fileira"), "aj_rows-3");
}
static int sobrePessoa(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Pes *v = calloc(12, sizeof *v);
  char cam[80], *b, nasc[16] = "", morte[16] = "", lugar[160] = "", d[64];
  int fim, ny, nm, nd, hy, hm, hd, idade = -1;
  if (!v) return 0;
  if (!achar1(q, a, q->pessoa, v, o, &fim)) { free(v); return fim; }
  snprintf(cam, sizeof cam, "/person/%ld", v->id);
  b = baixar(a, cam);
  if (!b) { free(v); return 0; }
  js_texto_raiz(b, "birthday", nasc, sizeof nasc);
  js_texto_raiz(b, "deathday", morte, sizeof morte);
  js_texto_raiz(b, "place_of_birth", lugar, sizeof lugar);
  free(b);
  if (iso(nasc, &ny, &nm, &nd) && iso(morte[0] ? morte : a->hoje, &hy, &hm, &hd)) idade = hy - ny - (hm < nm || (hm == nm && hd < nd));
  pessoaCena(o, v);
  o->tipo = PCT_PESSOA_TITULOS;
  dataTxt(nasc, d, sizeof d);
  switch (q->fato) {
    case PFATO_IDADE:
      if (idade < 0) { COPIA(o->linha, i18n("A idade não foi informada")); COPIA(o->apoio, v->nome); break; }
      if (morte[0]) { char m[64]; dataTxt(morte, m, sizeof m); snprintf(o->linha, sizeof o->linha, i18n("Morreu aos %d anos"), idade); COPIA(o->apoio, m); }
      else { snprintf(o->linha, sizeof o->linha, i18n("%d anos"), idade); snprintf(o->apoio, sizeof o->apoio, i18n("Nasceu em %s."), d); }
      break;
    case PFATO_NASCEU:
      if (!d[0] || !nasc[0]) { COPIA(o->linha, i18n("A data não foi informada")); COPIA(o->apoio, v->nome); break; }
      COPIA(o->linha, d); COPIA(o->apoio, lugar); break;
    case PFATO_MORREU:
      if (!morte[0]) { COPIA(o->linha, v->nome); COPIA(o->apoio, i18n("Não há registro de morte.")); break; }
      dataTxt(morte, d, sizeof d); COPIA(o->linha, d); if (idade >= 0) snprintf(o->apoio, sizeof o->apoio, i18n("Morreu aos %d anos"), idade); break;
    case PFATO_ORIGEM:
      if (lugar[0]) { COPIA(o->linha, lugar); COPIA(o->apoio, v->nome); }
      else { COPIA(o->linha, i18n("O lugar não foi informado")); COPIA(o->apoio, v->nome); }
      break;
    default: COPIA(o->linha, v->nome); if (v->obra[0]) snprintf(o->apoio, sizeof o->apoio, i18n("Conhecido por %s."), v->obra); break;
  }
  pessoaTitulos(a, o, v, PAPEL_QUALQUER, 0);
  pessoaBotoes(o);
  free(v);
  return 1;
}

// ---- elenco, papel e equipe -----------------------------------------------------
static int gente(const char *b, PecaResposta *o, const char *papel, Pes *achado) {
  int melhor = 0;
  for (const char *p = js_array(b, NULL, "cast"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    PecaItem e;
    char *z;
    memset(&e, 0, sizeof e);
    e.tipo = PI_PESSOA;
    if (!js_texto_raiz_em(p, f, "name", e.nome, sizeof e.nome)) continue;
    js_texto_raiz_em(p, f, "character", e.sub, sizeof e.sub);
    if ((z = strstr(e.sub, " (voice)"))) *z = 0;
    if ((z = strstr(e.sub, " / "))) *z = 0;
    e.tmdb = (long)realRaiz(p, f, "id");
    imagem(p, f, "profile_path", IMG("w342"), e.img, sizeof e.img);
    if (papel) {
      int c = nomeCasa(e.sub, papel);
      if (c > melhor) {
        melhor = c;
        memset(achado, 0, sizeof *achado);
        achado->id = e.tmdb; COPIA(achado->nome, e.nome); COPIA(achado->foto, e.img); COPIA(achado->obra, e.sub);
      }
    }
    if (o->nItens < PC_ITENS && e.img[0]) o->item[o->nItens++] = e;
  }
  return melhor;
}
static int elenco(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  Pes p;
  char cam[80], *b, n[24];
  int papel = q->quer == PQ_PAPEL, k;
  if (acharObra(a, q->obra, q->midia, q->fraco, &t) != 1) return 0;
  snprintf(cam, sizeof cam, "/%s/%ld/credits", t.tv ? "tv" : "movie", t.id);
  if (!(b = baixar(a, cam))) return 0;
  k = gente(b, o, papel ? q->papel : NULL, &p);
  free(b);
  if (papel && k) {
    memset(o->item, 0, sizeof o->item); o->nItens = 0;
    pessoaCena(o, &p);
    o->cena.tituloTmdb = t.id; o->cena.tituloSerie = t.tv;
    o->tipo = PCT_PESSOA_TITULOS;
    COPIA(o->linha, p.nome);
    k = pessoaTitulos(a, o, &p, PAPEL_ATUA, t.id);
    if (k > 1) snprintf(o->apoio, sizeof o->apoio, i18n("Também está nestes %s títulos."), quantos(k, n, sizeof n));
    else snprintf(o->apoio, sizeof o->apoio, i18n("Faz %s em %s."), p.obra, t.nome);
    pessoaBotoes(o);
    return 1;
  }
  tituloCena(o, &t);
  o->tipo = PCT_PESSOAS;
  if (!o->nItens) {
    o->tipo = PCT_CENA;
    COPIA(o->linha, i18n("O elenco não foi informado")); COPIA(o->apoio, t.nome);
    botaoVer(o);
    return 1;
  }
  if (papel) {
    snprintf(o->linha, sizeof o->linha, i18n("Não achei %s no elenco"), q->papel);
    snprintf(o->apoio, sizeof o->apoio, i18n("Estes são os primeiros nomes de %s."), t.nome);
  } else {
    if (o->nItens >= 3) snprintf(o->linha, sizeof o->linha, i18n("%s, %s e %s"), o->item[0].nome, o->item[1].nome, o->item[2].nome);
    else if (o->nItens == 2) snprintf(o->linha, sizeof o->linha, i18n("%s e %s"), o->item[0].nome, o->item[1].nome);
    else COPIA(o->linha, o->item[0].nome);
    COPIA(o->apoio, i18n(o->nItens >= 3 ? "Os três primeiros nomes do elenco." : "Os primeiros nomes do elenco."));
  }
  if (o->nItens > 3) botao(o, PCA_ELENCO, i18n("Todo o elenco"), "aj_users");
  botaoVer(o);
  return 1;
}
static const char *fezTxt(int equipe) {
  switch (equipe) {
    case PEQ_DIRECAO: return i18n("Dirigiu %s. Também fez estes títulos.");
    case PEQ_ROTEIRO: return i18n("Escreveu %s. Também fez estes títulos.");
    case PEQ_MUSICA: return i18n("Compôs a música de %s. Também fez estes títulos.");
    default: return i18n("Criou %s. Também fez estes títulos.");
  }
}
static int equipe(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  Pes p;
  char cam[120], *b, outros[160] = "";
  int n = 0, criou = 0;
  memset(&p, 0, sizeof p);
  if (acharObra(a, q->obra, q->equipe == PEQ_CRIACAO ? PMID_SERIE : q->midia, q->fraco, &t) != 1) return 0;
  snprintf(cam, sizeof cam, "/%s/%ld?append_to_response=credits", t.tv ? "tv" : "movie", t.id);
  if (!(b = baixar(a, cam))) return 0;
  // Serie nao tem UM diretor: quem responde por ela e quem a criou.
  criou = t.tv && q->equipe != PEQ_MUSICA;
  for (const char *e = js_array(b, NULL, criou ? "created_by" : "crew"); e; e = js_prox(js_fim(e))) {
    const char *f = js_fim(e);
    char job[48] = "", nome[96] = "";
    if (!criou) {
      js_texto_raiz_em(e, f, "job", job, sizeof job);
      if (q->equipe == PEQ_ROTEIRO ? strcmp(job, "Screenplay") && strcmp(job, "Writer") : q->equipe == PEQ_MUSICA ? strcmp(job, "Original Music Composer") : strcmp(job, "Director")) continue;
    }
    if (!js_texto_raiz_em(e, f, "name", nome, sizeof nome)) continue;
    if (!n) {
      COPIA(p.nome, nome); p.id = (long)realRaiz(e, f, "id");
      imagem(e, f, "profile_path", IMG("w342"), p.foto, sizeof p.foto);
    } else if (n < 3 && !strstr(o->linha, nome)) { size_t z = strlen(outros); snprintf(outros + z, sizeof outros - z, "%s%s", z ? ", " : "", nome); }
    n++;
  }
  free(b);
  if (!p.id) {
    tituloCena(o, &t);
    o->tipo = PCT_CENA;
    COPIA(o->linha, i18n("Essa informação não consta")); COPIA(o->apoio, t.nome);
    botaoVer(o);
    return 1;
  }
  pessoaCena(o, &p);
  o->cena.tituloTmdb = t.id; o->cena.tituloSerie = t.tv;
  o->tipo = PCT_PESSOA_TITULOS;
  if (outros[0]) snprintf(o->linha, sizeof o->linha, i18n("%s e %s"), p.nome, outros); else COPIA(o->linha, p.nome);
  snprintf(o->apoio, sizeof o->apoio, fezTxt(criou ? PEQ_CRIACAO : q->equipe), t.nome);
  if (!pessoaTitulos(a, o, &p, criou ? PAPEL_QUALQUER : q->equipe == PEQ_ROTEIRO ? PAPEL_ROT : q->equipe == PEQ_MUSICA ? PAPEL_MUS : PAPEL_DIR, t.id))
    COPIA(o->apoio, t.nome);
  pessoaBotoes(o);
  return 1;
}

// ---- series --------------------------------------------------------------------
typedef struct { int t, e, min; char data[12], nome[120]; } Ep;
static void lerEp(const char *b, const char *chave, Ep *x) {
  const char *p = js_valor_raiz_em(b, NULL, chave), *f;
  memset(x, 0, sizeof *x);
  if (!p || *p != '{') return;
  f = js_fim(p);
  x->t = numRaiz(p, f, "season_number"); x->e = numRaiz(p, f, "episode_number"); x->min = numRaiz(p, f, "runtime");
  js_texto_raiz_em(p, f, "air_date", x->data, sizeof x->data);
  js_texto_raiz_em(p, f, "name", x->nome, sizeof x->nome);
}
static void temporadaEp(int t, int e, char *d, size_t n) { snprintf(d, n, i18n("T%d E%d"), t, e); }
// Lancamento no pais; sem ele, o mundial.
static void estreiaNoPais(const char *b, const char *pais, char *d, size_t n) {
  const char *r = js_valor_raiz_em(b, NULL, "release_dates");
  if (!r || *r != '{') return;
  for (const char *p = js_array(r, js_fim(r), "results"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    char k[4] = "", cedo[12] = "";
    js_texto_raiz_em(p, f, "iso_3166_1", k, sizeof k);
    if (strcmp(k, pais)) continue;
    for (const char *e = js_array(p, f, "release_dates"); e; e = js_prox(js_fim(e))) {
      char x[40] = ""; int tp = numRaiz(e, js_fim(e), "type");
      js_texto_raiz_em(e, js_fim(e), "release_date", x, sizeof x);
      x[10] = 0;
      if (tp >= 2 && tp <= 4 && x[0] && (!cedo[0] || strcmp(x, cedo) < 0)) COPIA(cedo, x);
    }
    if (cedo[0]) snprintf(d, n, "%s", cedo);
    return;
  }
}
static void contagem(PecaResposta *o, int d, const char *data) {
  if (d == 0) COPIA(o->linha, i18n("Sai hoje"));
  else if (d == 1) COPIA(o->linha, i18n("Sai amanhã"));
  else dataTxt(data, o->linha, sizeof o->linha);
  if (d > 0) { snprintf(o->grande, sizeof o->grande, "%d", d); COPIA(o->unidade, i18n(d == 1 ? "dia" : "dias")); }
}
// A resposta de data e de situacao de uma serie. `ul->t` 0 = a temporada do ultimo nao e conhecida
// (a agenda da TV guarda so o dia); `ne` 0 = sem a contagem.
static void serieData(PecaResposta *o, int quer, const char *hoje, const Ep *px, const Ep *ul, int nt, int ne) {
  char te[24], tmp[64], tp[40];
  int d;
  COPIA(o->dataProx, px->data); COPIA(o->dataUlt, ul->data); o->proxT = px->t; o->proxE = px->e;
  if (ul->data[0] && ul->t > 0) {
    dataTxt(ul->data, tmp, sizeof tmp); temporadaEp(ul->t, ul->e, te, sizeof te);
    snprintf(o->dado, sizeof o->dado, i18n("Último episódio: %s, em %s"), te, tmp);
  }
  d = px->data[0] ? sensepeca_dias_entre(hoje, px->data) : -99999;
  if (quer == PQ_SITUACAO) {
    if (!strcmp(o->status, "Canceled") || !strcmp(o->status, "Cancelled")) COPIA(o->linha, i18n("A série foi cancelada"));
    else if (!strcmp(o->status, "Ended")) COPIA(o->linha, i18n("A série terminou"));
    else COPIA(o->linha, i18n("A série continua"));
    if (d >= 0) { dataTxt(px->data, tmp, sizeof tmp); snprintf(o->apoio, sizeof o->apoio, i18n("O próximo episódio sai em %s."), tmp); }
    else if (!strcmp(o->status, "Ended") || !strncmp(o->status, "Cance", 5)) { if (ne > 0) snprintf(o->apoio, sizeof o->apoio, i18n("Temporadas: %d. Episódios: %d."), nt, ne); else COPIA(o->apoio, i18n("Não há novos episódios previstos.")); }
    else COPIA(o->apoio, i18n("A próxima estreia ainda não tem data."));
  } else if (ul->data[0] && !sensepeca_dias_entre(hoje, ul->data)) {
    COPIA(o->linha, i18n("Já saiu hoje"));
    if (ul->t > 0) { temporadaEp(ul->t, ul->e, te, sizeof te); snprintf(o->apoio, sizeof o->apoio, i18n("É o %s."), te); }
    o->dado[0] = 0;
  } else if (d >= 0) {
    contagem(o, d, px->data);
    temporadaTxt(px->t, tp, sizeof tp);
    if (px->e == 1) snprintf(o->apoio, sizeof o->apoio, i18n("%s, com a estreia da %s."), diaSemana(px->data), tp);
    else snprintf(o->apoio, sizeof o->apoio, i18n("%s, com o episódio %d da %s."), diaSemana(px->data), px->e, tp);
    temporadaEp(px->t, px->e, te, sizeof te);
    snprintf(o->dado, sizeof o->dado, "%.100s", o->cena.nome); juntar(o->dado, sizeof o->dado, te);
  } else if (!strcmp(o->status, "Ended")) { COPIA(o->linha, i18n("A série terminou")); COPIA(o->apoio, i18n("Não há novos episódios previstos.")); }
  else if (!strncmp(o->status, "Cance", 5)) { COPIA(o->linha, i18n("A série foi cancelada")); COPIA(o->apoio, i18n("Não há novos episódios previstos.")); }
  else { COPIA(o->linha, i18n("Ainda sem data")); COPIA(o->apoio, i18n("A série continua, mas a estreia não foi anunciada.")); }
  if (d >= 0) { botao(o, PCA_AVISAR, i18n("Avisar na estreia"), "aj_bell"); botao(o, PCA_PAGINA, i18n("Ver página"), "aj_info"); }
  else if (!strcmp(o->status, "Ended") || !strncmp(o->status, "Cance", 5)) { botao(o, PCA_PAGINA, i18n("Ver página"), "aj_info"); botao(o, PCA_PARECIDAS, i18n("Parecidas"), "aj_layers"); }
  else { botao(o, PCA_AVISAR_SAIR, i18n("Avisar quando sair"), "aj_bell"); botao(o, PCA_PARECIDAS, i18n("Parecidas"), "aj_layers"); }
}
static int dataObra(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  char cam[120], *b;
  Ep px, ul;
  int d;
  if (acharObra(a, q->obra, q->midia, q->fraco, &t) != 1) return 0;
  tituloCena(o, &t);
  o->tipo = PCT_CENA;
  snprintf(cam, sizeof cam, "/%s/%ld?append_to_response=external_ids%s", t.tv ? "tv" : "movie", t.id, t.tv ? "" : ",release_dates");
  if (!(b = baixar(a, cam))) return 0;
  js_texto(b, NULL, "imdb_id", o->cena.imdb, sizeof o->cena.imdb);
  js_texto_raiz(b, "status", o->status, sizeof o->status);
  if (!t.tv) {
    char dt[12];
    COPIA(dt, t.data);
    estreiaNoPais(b, a->pais, dt, sizeof dt);
    free(b);
    COPIA(o->dataProx, dt);
    d = sensepeca_dias_entre(a->hoje, dt);
    COPIA(o->dado, t.nome);
    if (d == -99999) { COPIA(o->linha, i18n("Ainda sem data")); COPIA(o->apoio, i18n("A estreia não foi anunciada.")); o->dado[0] = 0; botao(o, PCA_AVISAR_SAIR, i18n("Avisar quando sair"), "aj_bell"); }
    else if (d < 0) { char x[64]; dataTxt(dt, x, sizeof x); COPIA(o->linha, i18n("Já estreou")); snprintf(o->apoio, sizeof o->apoio, i18n("Foi em %s."), x); o->dado[0] = 0; }
    else { contagem(o, d, dt); COPIA(o->apoio, diaSemana(dt)); botao(o, PCA_AVISAR, i18n("Avisar na estreia"), "aj_bell"); }
    botao(o, PCA_PAGINA, i18n("Ver página"), "aj_info");
    return 1;
  }
  lerEp(b, "next_episode_to_air", &px); lerEp(b, "last_episode_to_air", &ul);
  { int nt = numRaiz(b, NULL, "number_of_seasons"), ne = numRaiz(b, NULL, "number_of_episodes");
    free(b);
    serieData(o, q->quer, a->hoje, &px, &ul, nt, ne); }
  return 1;
}
int sensepeca_data_local(const PecaPedido *q, const PecaLocal *l, const char *hoje, PecaResposta *o) {
  Ep px, ul;
  int temData, acabou;
  if (!q || !l || !hoje || !o || (q->quer != PQ_DATA && q->quer != PQ_SITUACAO) || !l->imdb || !l->imdb[0]) return 0;
  acabou = l->status && (!strcmp(l->status, "Ended") || !strcmp(l->status, "Canceled"));
  temData = l->dataProx && sensepeca_dias_entre(hoje, l->dataProx) >= 0 && l->t > 0 && l->e > 0;
  if (!temData && !acabou) return 0;   // a agenda pode estar atrasada: sem data, quem diz e o TMDB
  memset(o, 0, sizeof *o); memset(&px, 0, sizeof px); memset(&ul, 0, sizeof ul);
  o->cena.tipo = PI_SERIE;
  COPIA(o->cena.nome, l->titulo); COPIA(o->cena.imdb, l->imdb);
  COPIA(o->cena.img, l->poster ? l->poster : ""); COPIA(o->cena.fundo, l->fundo ? l->fundo : "");
  COPIA(o->status, l->status ? l->status : "");
  if (temData) { px.t = l->t; px.e = l->e; COPIA(px.data, l->dataProx); }
  if (l->dataUlt) COPIA(ul.data, l->dataUlt);
  o->tipo = PCT_CENA;
  serieData(o, q->quer, hoje, &px, &ul, 0, 0);
  o->pedido = *q;
  return 1;
}

typedef struct { int t, e, nota, votos, min; char nome[120], still[160], data[12]; } EpNota;
static int cmpEp(const void *x, const void *y) { const EpNota *a = x, *b = y; return a->nota != b->nota ? b->nota - a->nota : b->votos - a->votos; }
static int visto(const char *imdb, int t, int e) { return imdb[0] && vistoep_estado && vistoep_estado(imdb, t, e) == 1; }
static int melhorEp(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  char cam[420], *b, k[8], te[24], tp[40];
  int nt, n = 0, i, vi;
  EpNota *v;
  if (acharObra(a, q->obra, PMID_SERIE, q->fraco, &t) != 1 || !t.tv) return 0;
  snprintf(cam, sizeof cam, "/tv/%ld?append_to_response=external_ids", t.id);
  if (!(b = baixar(a, cam))) return 0;
  tituloCena(o, &t);
  js_texto(b, NULL, "imdb_id", o->cena.imdb, sizeof o->cena.imdb);
  nt = numRaiz(b, NULL, "number_of_seasons");
  free(b);
  if (nt < 1 || !(v = calloc(1200, sizeof *v))) return 0;
  for (int de = 1; de <= nt; de += 20) {   // o TMDB junta ate 20 temporadas num pedido
    size_t z = (size_t)snprintf(cam, sizeof cam, "/tv/%ld?append_to_response=", t.id);
    for (i = de; i <= nt && i < de + 20; i++) z += (size_t)snprintf(cam + z, sizeof cam - z, "%sseason/%d", i > de ? "," : "", i);
    if (!(b = baixar(a, cam))) break;
    for (i = de; i <= nt && i < de + 20; i++) {
      char ch[16];
      const char *s, *p;
      snprintf(ch, sizeof ch, "season/%d", i);
      if (!(s = js_valor_raiz_em(b, NULL, ch)) || *s != '{') continue;
      for (p = js_array(s, js_fim(s), "episodes"); p && n < 1200; p = js_prox(js_fim(p))) {
        const char *f = js_fim(p);
        EpNota *e = &v[n];
        memset(e, 0, sizeof *e);
        e->t = i; e->e = numRaiz(p, f, "episode_number"); e->min = numRaiz(p, f, "runtime");
        e->nota = (int)(realRaiz(p, f, "vote_average") * 10.0 + 0.5); e->votos = numRaiz(p, f, "vote_count");
        js_texto_raiz_em(p, f, "name", e->nome, sizeof e->nome); js_texto_raiz_em(p, f, "air_date", e->data, sizeof e->data);
        imagem(p, f, "still_path", IMG("w1280"), e->still, sizeof e->still);
        if (e->nota > 0 && e->votos >= 5 && e->data[0] && strcmp(e->data, a->hoje) <= 0) n++;
      }
    }
    free(b);
  }
  o->tipo = PCT_CENA;
  if (!n) {
    free(v);
    COPIA(o->linha, i18n("Ainda sem notas")); COPIA(o->apoio, i18n("Poucas pessoas avaliaram os episódios."));
    botaoVer(o);
    return 1;
  }
  qsort(v, (size_t)n, sizeof *v, cmpEp);
  notaTxt(v[0].nota, k, sizeof k);
  temporadaEp(v[0].t, v[0].e, te, sizeof te);
  vi = visto(o->cena.imdb, v[0].t, v[0].e);
  o->cena.t = v[0].t; o->cena.e = v[0].e;
  snprintf(o->linha, sizeof o->linha, i18n("%s, com nota %s"), vi ? v[0].nome : te, k);
  if (vi) {
    snprintf(o->apoio, sizeof o->apoio, i18n("É o episódio %d da %s."), v[0].e, temporadaTxt(v[0].t, tp, sizeof tp));
    if (v[0].still[0]) COPIA(o->cena.fundo, v[0].still);
  } else COPIA(o->apoio, i18n("Você ainda não viu, então o nome fica escondido."));
  { char d[24];
    duraTxt(v[0].min, d, sizeof d);
    COPIA(o->grande, ""); COPIA(o->dado, vi ? te : t.nome); juntar(o->dado, sizeof o->dado, d); }
  COPIA(o->fileira, vi ? v[0].nome : te);   // o nome grande da cena
  for (i = 1; i < n && i < 3; i++) {
    PecaItem *e = &o->item[o->nItens++];
    int x = visto(o->cena.imdb, v[i].t, v[i].e);
    temporadaEp(v[i].t, v[i].e, te, sizeof te);
    e->tipo = PI_EPISODIO; e->tmdb = t.id; e->t = v[i].t; e->e = v[i].e;
    COPIA(e->imdb, o->cena.imdb);
    COPIA(e->nome, x ? v[i].nome : te); COPIA(e->sub, x ? te : i18n("Ainda não visto"));
    COPIA(e->img, x && v[i].still[0] ? v[i].still : t.fundo);
    notaTxt(v[i].nota, e->dir, sizeof e->dir);
  }
  free(v);
  botao(o, PCA_TOCAR, i18n(vi ? "Rever" : "Assistir"), "aj_play");
  botao(o, PCA_EPISODIOS, i18n("Ver episódios"), "aj_list");
  return 1;
}

void sensepeca_ritmo(PecaResposta *r, int porDia, const char *hoje) {
  char fim[12], d[64];
  if (r->faltam <= 0) return;
  if (porDia < 1) porDia = 1;
  sensepeca_somar_dias(hoje, (r->faltam + porDia - 1) / porDia - 1, fim, sizeof fim);
  dataTxt(fim, d, sizeof d);
  snprintf(r->apoio, sizeof r->apoio, i18n(porDia > 1 ? "Dois por dia, você termina em %s." : "Um por dia, você termina em %s."), d);
}
static int falta(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  char cam[120], *b, te[24], h[24];
  Ep ul;
  int total = 0, vistos = 0, nt = 0, pt = 0, pe = 0, tot = 0, acabou;
  if (acharObra(a, q->obra, PMID_SERIE, q->fraco, &t) != 1 || !t.tv) return 0;
  tituloCena(o, &t);
  snprintf(cam, sizeof cam, "/tv/%ld?append_to_response=external_ids", t.id);
  if (!(b = baixar(a, cam))) return 0;
  js_texto(b, NULL, "imdb_id", o->cena.imdb, sizeof o->cena.imdb);
  js_texto_raiz(b, "status", o->status, sizeof o->status);
  lerEp(b, "last_episode_to_air", &ul);
  o->minEp = ul.min;
  { const char *r = js_valor_raiz_em(b, NULL, "episode_run_time"); if (r && *r == '[' && atoi(r + 1) > 0) o->minEp = atoi(r + 1); }
  for (const char *p = js_array(b, NULL, "seasons"); p; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    int s = numRaiz(p, f, "season_number"), n = numRaiz(p, f, "episode_count"), v = 0;
    if (s < 1 || n < 1) continue;
    nt++;
    if (ul.t && s > ul.t) continue;          // ainda nao estreou
    if (ul.t && s == ul.t && ul.e < n) n = ul.e;   // no ar: so o que ja saiu
    for (int e = 1; e <= n; e++) {
      if (visto(o->cena.imdb, s, e)) v++;
      else if (!pt) { pt = s; pe = e; }
    }
    total += n; vistos += v;
    if (o->nTemp == PC_TEMPS) memmove(o->temp, o->temp + 1, sizeof o->temp[0] * (PC_TEMPS - 1)); else o->nTemp++;
    o->temp[o->nTemp - 1].t = s; o->temp[o->nTemp - 1].n = n; o->temp[o->nTemp - 1].vistos = v;
  }
  free(b);
  if (!total) return 0;
  o->tipo = PCT_TEMPORADAS;
  o->faltam = total - vistos;
  tot = o->faltam * o->minEp;
  acabou = !strcmp(o->status, "Ended") || !strncmp(o->status, "Cance", 5);
  if (q->fato) {
    if (q->fato == PFATO_TEMPORADAS) snprintf(o->linha, sizeof o->linha, i18n(nt == 1 ? "É %d temporada" : "São %d temporadas"), nt);
    else snprintf(o->linha, sizeof o->linha, i18n("São %d episódios"), total);
    snprintf(o->apoio, sizeof o->apoio, i18n("Já saíram %d episódios. Você viu %d."), total, vistos);
  } else if (!o->faltam) {
    COPIA(o->linha, i18n("Você está em dia"));
    COPIA(o->apoio, i18n(acabou ? "Você viu todos os episódios." : "Você viu todos os episódios que já saíram."));
  } else {
    snprintf(o->linha, sizeof o->linha, i18n(o->faltam == 1 ? "Falta %d episódio" : "Faltam %d episódios"), o->faltam);
    sensepeca_ritmo(o, 1, a->hoje);
  }
  if (o->faltam > 0) {
    PecaItem *e = &o->item[o->nItens++];
    e->tipo = PI_EPISODIO; e->tmdb = t.id; e->t = pt; e->e = pe;
    COPIA(e->imdb, o->cena.imdb); COPIA(e->img, t.fundo);
    temporadaEp(pt, pe, te, sizeof te);
    snprintf(e->nome, sizeof e->nome, i18n(vistos ? "Continuar em %s" : "Começar em %s"), te);
    duraTxt(o->minEp, e->sub, sizeof e->sub);
    if (tot >= 60) { snprintf(h, sizeof h, i18n("%d h ao todo"), (tot + 30) / 60); COPIA(e->dir, h); }
    botao(o, PCA_RITMO, i18n("Dois por dia"), "aj_gauge");
    botao(o, PCA_LEMBRAR, i18n("Lembrar todo dia"), "aj_bell");
  } else { botao(o, PCA_PARECIDAS, i18n("Parecidas"), "aj_layers"); botaoVer(o); }
  return 1;
}

// ---- filmes: ordem, onde e fatos -------------------------------------------------
static int cmpTitData(const void *x, const void *y) {
  const Tit *a = x, *b = y;
  if (!a->data[0] || !b->data[0]) return !a->data[0] - !b->data[0];
  return strcmp(a->data, b->data);
}
// "O Senhor dos Aneis: As Duas Torres" -> "As Duas Torres" quando a saga ja esta na pergunta.
static const char *semSaga(const char *nome) {
  const char *p = strstr(nome, ": ");
  if (!p) return nome;
  p += 2;
  return strlen(p) >= 4 ? p : nome;
}
static int ordem(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t, v[40];
  char cam[400], enc[300], *b, saga[120] = "", k[24], d[24];
  long col = 0;
  int n = 0, i, eu = -1, com = 0, todos = 1, soma = 0;
  if (acharObraPeso(a, q->obra, PMID_FILME, q->fraco, q->fato == PSEQ_TODOS ? 30.0f : 12.0f, &t) != 1) return 0;
  if (!t.tv) {
    snprintf(cam, sizeof cam, "/movie/%ld", t.id);
    if (!(b = baixar(a, cam))) return 0;
    { const char *c = js_valor_raiz_em(b, NULL, "belongs_to_collection");
      if (c && *c == '{') col = (long)realRaiz(c, js_fim(c), "id"); }
    free(b);
  }
  if (!col && q->fato == PSEQ_TODOS) {
    codificar(q->obra, enc, sizeof enc);
    snprintf(cam, sizeof cam, "/search/collection?query=%s", enc);
    if ((b = baixar(a, cam))) {
      const char *p = js_array(b, NULL, "results");
      if (p) { char nm[160] = ""; js_texto_raiz_em(p, js_fim(p), "name", nm, sizeof nm); if (nomeCasa(nm, q->obra)) col = (long)realRaiz(p, js_fim(p), "id"); }
      free(b);
    }
  }
  if (!col) {
    tituloCena(o, &t);
    o->tipo = PCT_CENA;
    COPIA(o->linha, i18n("Não faz parte de uma saga")); COPIA(o->apoio, i18n("Pode ver sem se preocupar com a ordem."));
    botaoVer(o);
    return 1;
  }
  snprintf(cam, sizeof cam, "/collection/%ld", col);
  if (!(b = baixar(a, cam))) return 0;
  js_texto_raiz(b, "name", saga, sizeof saga);
  for (const char *p = js_array(b, NULL, "parts"); p && n < 40; p = js_prox(js_fim(p))) if (lerTit(p, js_fim(p), 0, &v[n])) n++;
  free(b);
  if (!n) return 0;
  qsort(v, (size_t)n, sizeof *v, cmpTitData);
  for (i = 0; i < n; i++) if (v[i].id == t.id) eu = i;
  if (q->fato != PSEQ_TODOS && eu >= 0) {
    int alvo = q->fato == PSEQ_DEPOIS ? eu + 1 : eu - 1;
    if (alvo < 0 || alvo >= n) {
      tituloCena(o, &t);
      o->tipo = PCT_CENA;
      COPIA(o->linha, i18n(q->fato == PSEQ_DEPOIS ? "É o último da saga" : "É o primeiro da saga")); COPIA(o->apoio, t.nome);
      botaoVer(o);
      return 1;
    }
    tituloCena(o, &v[alvo]);
    o->tipo = PCT_CENA;
    COPIA(o->linha, v[alvo].nome);
    snprintf(o->apoio, sizeof o->apoio, i18n(q->fato == PSEQ_DEPOIS ? "Vem depois de %s." : "Vem antes de %s."), t.nome);
    { int m = filmeMin(a, &o->cena); duraTxt(m, d, sizeof d); snprintf(o->dado, sizeof o->dado, "%d", v[alvo].ano); juntar(o->dado, sizeof o->dado, d); }
    botaoVer(o);
    botao(o, PCA_SALVAR, i18n("Salvar"), "aj_bookmark");
    return 1;
  }
  o->tipo = PCT_CARTAZES;
  tituloCena(o, &v[0]);
  for (i = 0; i < n && o->nItens < PC_ITENS; i++) {
    PecaItem *e = &o->item[o->nItens];
    int m = 0;
    itemDe(&v[i], e);
    if (resta(a) > 900) m = filmeMin(a, e);
    if (m) { soma += m; com++; } else todos = 0;
    snprintf(e->rot, sizeof e->rot, "%d. %s", o->nItens + 1, semSaga(v[i].nome));
    duraTxt(m, d, sizeof d);
    if (v[i].ano) snprintf(e->sub, sizeof e->sub, "%d", v[i].ano);
    juntar(e->sub, sizeof e->sub, d);
    o->nItens++;
  }
  snprintf(o->linha, sizeof o->linha, i18n("Comece por %s"), semSaga(v[0].nome));
  duraTxt(soma, d, sizeof d);
  if (todos && com > 1) snprintf(o->apoio, sizeof o->apoio, i18n("São %s filmes, %s no total."), quantos(n, k, sizeof k), d);
  else if (n > 1) snprintf(o->apoio, sizeof o->apoio, i18n("São %s filmes."), quantos(n, k, sizeof k));
  botao(o, PCA_SEQUENCIA, i18n("Ver em sequência"), "aj_list-video");
  if (n == 3) COPIA(k, i18n("Salvar os três")); else COPIA(k, i18n("Salvar todos"));
  botao(o, PCA_SALVAR, k, "aj_bookmark");
  return 1;
}
enum { S_ASSINA = 1, S_GRATIS = 2, S_ALUGA = 4, S_COMPRA = 8 };
static int onde(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  static const struct { const char *k; int b; } G[5] = { { "flatrate", S_ASSINA }, { "free", S_GRATIS }, { "ads", S_GRATIS }, { "rent", S_ALUGA }, { "buy", S_COMPRA } };
  struct { char nome[64], logo[160]; int como; } s[24];
  Tit t;
  char cam[80], *b;
  const char *r, *c = NULL, *f = NULL;
  int n = 0, i, alug = 0;
  if (acharObra(a, q->obra, q->midia, q->fraco, &t) != 1) return 0;
  snprintf(cam, sizeof cam, "/%s/%ld/watch/providers", t.tv ? "tv" : "movie", t.id);
  if (!(b = baixar(a, cam))) return 0;
  memset(s, 0, sizeof s);
  r = js_valor_raiz_em(b, NULL, "results");
  if (r && *r == '{') c = js_valor_raiz_em(r, js_fim(r), a->pais);
  if (c && *c == '{') f = js_fim(c);
  for (int g = 0; f && g < 5; g++)
    for (const char *p = js_array(c, f, G[g].k); p; p = js_prox(js_fim(p))) {
      char nm[64] = "";
      js_texto_raiz_em(p, js_fim(p), "provider_name", nm, sizeof nm);
      { char *z = strstr(nm, " with Ads"); if (z) *z = 0; if ((z = strstr(nm, " Standard"))) *z = 0; if ((z = strstr(nm, " Amazon Channel"))) *z = 0; }
      if (!nm[0]) continue;
      for (i = 0; i < n && strcmp(s[i].nome, nm); i++) {}
      if (i == 24) continue;
      if (i == n) { n++; COPIA(s[i].nome, nm); imagem(p, js_fim(p), "logo_path", IMG("w92"), s[i].logo, sizeof s[i].logo); }
      s[i].como |= G[g].b;
    }
  free(b);
  tituloCena(o, &t);
  if (n) o->tipo = PCT_LINHAS; else o->tipo = PCT_CENA;
  for (i = 0; i < n; i++) {
    int k = s[i].como;
    PecaItem *e;
    if (!(k & (S_ASSINA | S_GRATIS))) alug++;
    if (o->nItens >= 4) continue;
    e = &o->item[o->nItens++];
    e->tipo = PI_SERVICO; e->t = (k & (S_ASSINA | S_GRATIS)) != 0;
    COPIA(e->nome, s[i].nome);
    COPIA(e->sub, i18n(k & S_ASSINA ? "Assinatura" : k & S_GRATIS ? "Grátis" : (k & (S_ALUGA | S_COMPRA)) == (S_ALUGA | S_COMPRA) ? "Aluguel ou compra" : k & S_ALUGA ? "Aluguel" : "Compra"));
  }
  if (!n) { COPIA(o->linha, i18n("Fora dos serviços agora")); snprintf(o->apoio, sizeof o->apoio, i18n("Nenhum serviço do seu país tem %s."), t.nome); }
  else {
    char k[24];
    snprintf(o->linha, sizeof o->linha, "%s, %s", s[0].nome,
             i18n(s[0].como & S_ASSINA ? "com assinatura" : s[0].como & S_GRATIS ? "de graça" : (s[0].como & S_ALUGA) ? "para alugar" : "para comprar"));
    if (s[0].como & (S_ASSINA | S_GRATIS)) {
      if (alug > 1) snprintf(o->apoio, sizeof o->apoio, i18n("Também dá para alugar ou comprar em %s serviços."), quantos(alug, k, sizeof k));
      else if (alug == 1) COPIA(o->apoio, i18n("Também dá para alugar ou comprar em um serviço."));
      else if (n > 1) snprintf(o->apoio, sizeof o->apoio, i18n("Também está em %s."), s[1].nome);
      else COPIA(o->apoio, i18n("É o único serviço do seu país com esse título."));
    } else COPIA(o->apoio, i18n("Nenhuma assinatura tem esse título agora."));
  }
  botaoVer(o);
  botao(o, PCA_SALVAR, i18n("Salvar"), "aj_bookmark");
  return 1;
}
static void dinheiro(double v, char *d, size_t n) {
  if (v >= 1e9) snprintf(d, n, i18n("US$ %d%c%d bilhões"), (int)(v / 1e9), virgula(), (int)(v / 1e8) % 10);
  else if (v >= 1e6) snprintf(d, n, i18n("US$ %d milhões"), (int)(v / 1e6 + 0.5));
  else snprintf(d, n, i18n("US$ %d mil"), (int)(v / 1e3 + 0.5));
}
static int temTema(const char *b, const char *tema) {
  const char *k = js_valor_raiz_em(b, NULL, "keywords"), *f, *p;
  if (!k || *k != '{') return 0;
  f = js_fim(k);
  if (!(p = js_array(k, f, "keywords"))) p = js_array(k, f, "results");
  for (; p; p = js_prox(js_fim(p))) { char n[80] = ""; js_texto_raiz_em(p, js_fim(p), "name", n, sizeof n); if (!strncmp(n, tema, strlen(tema))) return 1; }
  return 0;
}
static int sobreTitulo(const PecaPedido *q, const PecaAmbiente *a, PecaResposta *o) {
  Tit t;
  char cam[120], *b, x[64];
  double v;
  if (acharObra(a, q->obra, q->fato == PFATO_CUSTO || q->fato == PFATO_BILHETERIA ? PMID_FILME : q->midia, q->fraco, &t) != 1) return 0;
  snprintf(cam, sizeof cam, "/%s/%ld?append_to_response=external_ids,keywords,%s", t.tv ? "tv" : "movie", t.id, t.tv ? "content_ratings" : "release_dates");
  if (!(b = baixar(a, cam))) return 0;
  tituloCena(o, &t);
  js_texto(b, NULL, "imdb_id", o->cena.imdb, sizeof o->cena.imdb);
  o->tipo = PCT_CENA;
  if (t.ano) snprintf(o->dado, sizeof o->dado, "%d", t.ano);
  if (q->fato == PFATO_CUSTO || q->fato == PFATO_BILHETERIA) {
    v = realRaiz(b, NULL, q->fato == PFATO_CUSTO ? "budget" : "revenue");
    if (v < 1000) { COPIA(o->linha, i18n("O valor não foi informado")); COPIA(o->apoio, t.nome); }
    else {
      double r = realRaiz(b, NULL, q->fato == PFATO_CUSTO ? "revenue" : "budget");
      dinheiro(v, o->linha, sizeof o->linha);
      if (r >= 1000) { dinheiro(r, x, sizeof x); snprintf(o->apoio, sizeof o->apoio, i18n(q->fato == PFATO_CUSTO ? "Arrecadou %s nos cinemas." : "Custou %s para ser feito."), x); }
      else COPIA(o->apoio, t.nome);
    }
  } else if (q->fato == PFATO_IDADE_MIN) {
    const char *r = js_valor_raiz_em(b, NULL, t.tv ? "content_ratings" : "release_dates");
    char c[16] = "";
    if (r && *r == '{')
      for (const char *p = js_array(r, js_fim(r), "results"); p && !c[0]; p = js_prox(js_fim(p))) {
        char k[4] = "";
        js_texto_raiz_em(p, js_fim(p), "iso_3166_1", k, sizeof k);
        if (strcmp(k, a->pais)) continue;
        if (t.tv) js_texto_raiz_em(p, js_fim(p), "rating", c, sizeof c);
        else for (const char *e = js_array(p, js_fim(p), "release_dates"); e && !c[0]; e = js_prox(js_fim(e))) js_texto_raiz_em(e, js_fim(e), "certification", c, sizeof c);
      }
    if (!c[0]) { COPIA(o->linha, i18n("Sem classificação informada")); COPIA(o->apoio, i18n("Não consta para o seu país.")); }
    else if (!strcmp(c, "L")) { COPIA(o->linha, i18n("Livre")); COPIA(o->apoio, i18n("Para todas as idades.")); }
    else if (isdigit((unsigned char)c[0]) || (c[0] == 'A' && isdigit((unsigned char)c[1]))) { snprintf(o->linha, sizeof o->linha, i18n("%d anos"), atoi(c + (c[0] == 'A'))); COPIA(o->apoio, i18n("É a classificação no seu país.")); }
    else { COPIA(o->linha, c); COPIA(o->apoio, i18n("É a classificação no seu país.")); }
  } else {
    static const char *const B[][2] = { { "based on novel", "É baseado em um livro" }, { "based on book", "É baseado em um livro" }, { "based on short story", "É baseado em um conto" },
      { "based on true story", "É baseado em uma história real" }, { "based on comic", "É baseado em quadrinhos" }, { "based on manga", "É baseado em um mangá" },
      { "based on video game", "É baseado em um jogo" }, { "based on play", "É baseado em uma peça" }, { "biography", "Conta a vida de uma pessoa real" }, { "remake", "É uma nova versão de outra obra" } };
    COPIA(o->linha, i18n("A origem não foi informada"));
    for (size_t i = 0; i < sizeof B / sizeof *B; i++) if (temTema(b, B[i][0])) { COPIA(o->linha, i18n(B[i][1])); break; }
    COPIA(o->apoio, t.nome);
  }
  free(b);
  botaoVer(o);
  botao(o, PCA_SALVAR, i18n("Salvar"), "aj_bookmark");
  return 1;
}

int sensepeca_responder(const PecaPedido *p, const PecaAmbiente *a, PecaResposta *o) {
  int r = 0;
  if (!p || !a || !o || !a->hoje || !a->pais) return 0;
  memset(o, 0, sizeof *o);
  switch (p->quer) {
    case PQ_DATA: case PQ_SITUACAO: r = dataObra(p, a, o); break;
    case PQ_ELENCO: case PQ_PAPEL: r = elenco(p, a, o); break;
    case PQ_EQUIPE: r = equipe(p, a, o); break;
    case PQ_FILMES: case PQ_FILEIRA: r = filmes(p, a, o); break;
    case PQ_MELHOR_EP: r = melhorEp(p, a, o); break;
    case PQ_FALTA: r = falta(p, a, o); break;
    case PQ_ORDEM: r = ordem(p, a, o); break;
    case PQ_ONDE: r = onde(p, a, o); break;
    case PQ_PESSOA: r = sobrePessoa(p, a, o); break;
    case PQ_TITULO: r = sobreTitulo(p, a, o); break;
    default: break;
  }
  if (!r || !o->tipo) { memset(o, 0, sizeof *o); return 0; }
  o->rede = 1;
  o->pedido = *p;
  // "Eu Nunca..." no fim da frase ja traz o ponto.
  { size_t z = strlen(o->apoio); if (z > 1 && o->apoio[z - 1] == '.' && strchr(".?!", o->apoio[z - 2])) o->apoio[z - 1] = 0; }
  // A obra e a pessoa como o TMDB as escreve: "e o elenco?" continua dali.
  if (o->cena.tipo == PI_PESSOA && o->cena.tmdb) { o->pedido.pessoaId = o->cena.tmdb; COPIA(o->pedido.pessoa, o->cena.nome); }
  return 1;
}
void sensepeca_sem_rede(const PecaPedido *p, int offline, PecaResposta *o) {
  memset(o, 0, sizeof *o);
  o->tipo = PCT_LINHAS; o->rede = 1; o->pedido = *p;
  COPIA(o->linha, i18n(offline ? "Sem internet agora" : "A resposta não chegou"));
  COPIA(o->apoio, i18n(offline ? "Tente de novo quando a conexão voltar." : "A consulta falhou. Tente de novo em instantes."));
  botao(o, PCA_DENOVO, i18n("Tentar de novo"), "aj_rotate-cw");
}
