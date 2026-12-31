#include "pontoleg.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
/* Em ordem:
 *  1. Um pedaco de ~10 min da linha antiga (em volta do ponto; senao so antes
 *     e so depois) e procurado na linha nova inteira por autosync_alinhar.
 *  2. Aceito nao basta: um corte junto do ponto passa por la, porque quase
 *     todo o pedaco casa. As falas vizinhas do ponto, dos DOIS lados, tem de
 *     cair em cima das da fonte nova.
 *  3. Se so um lado cai, ha corte perto. O mapa de antes e o de depois
 *     delimitam a emenda: longe dela vale o mapa do lado do ponto; em cima
 *     dela, volta para a ultima fala segura antes do corte. */
#define PL_TRECHO 300.0       /* s para cada lado no primeiro pedaco */
#define PL_FOLGA 120.0        /* s alem da diferenca de duracao */
/* Perto do que o motor ja exige (0,78). Com 0,85/0,90 o corpus so recusava mais
 * pares bons de idiomas diferentes, sem evitar erro: quem garante o ponto sao
 * as falas vizinhas. Colado num corte vale PL_EMENDA_CONF. */
#define PL_CONF .80
#define PL_VIZINHAS 8         /* falas conferidas de cada lado do ponto */
#define PL_VIZ_MIN 5
#define PL_VIZ_SEG 300.0      /* s: o silencio entre cenas nao conta contra */
#define PL_VIZ_NOTA .70
#define PL_VIZ_PERTO .60      /* so as 4 mais perto */
#define PL_VIZ_BOA .90        /* dai para cima as 8 bastam */
#define PL_FIRMES 5           /* falas seguidas em cheio que bastam de um lado */
#define PL_FIRMES_EST 6
#define PL_UNICO 8            /* falas de cada lado na prova de lugar unico */
#define PL_TOL .50            /* s: inicio ou fim em cima de outro */
#define PL_TOL_EST .25        /* so o inicio fala: aperta */
#define PL_DEGRAU .30         /* s: salto entre as falas de antes e as de depois do ponto */
#define PL_SILENCIO 120.0     /* s sem fala em volta do ponto: nada a comparar */
#define PL_EMENDA_SILENCIO 60.0 /* o mesmo, com um corte por perto */
#define PL_EMENDA_CONF .85    /* e o alinhamento tem de ser melhor */
#define PL_EMENDA_FALAS 80    /* ate onde procurar a emenda, em falas */
#define PL_PONTA 8            /* falas da ponta: todas em cheio, menos meia */
#define PL_EMENDA_VAO 45.0    /* s de video novo que podem sobrar na emenda */
#define PL_EMENDA_SOLTAS 3    /* falas novas sem explicacao nesse vao */
#define PL_EMENDA_NOTA .80    /* as falas entre o ponto e a emenda, em media */
#define PL_EMENDA_VOLTA 20.0  /* s: mais filme que isto para tras, recusa */

typedef struct { double ini, fim; } Fala;
typedef struct { Fala *v; double *fins; int n; } Linha;
typedef struct {
  const PontoLegPedido *p;
  struct timespec inicio;
  int orcamento;
  Linha a, b;            /* so dialogo, por inicio */
  int estimado;          /* algum lado tem fim inventado: so o inicio vale */
  const LegendaDocumento *nova;
} Conta;
typedef struct { AutoSyncMapa *m; double conf, cob, esc; int falas; } Lado;

const char *pontoleg_motivo(PontoLegMotivo m) {
  static const char *const nomes[] = { "ok", "invalid", "no_line", "few_lines", "no_match",
    "uncertain", "too_far", "cancelled", "deadline", "out_of_memory" };
  return m >= 0 && m < (int)(sizeof nomes / sizeof *nomes) ? nomes[m] : "invalid";
}
static int passou(const Conta *c) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  double ms = (t.tv_sec - c->inicio.tv_sec) * 1000.0 + (t.tv_nsec - c->inicio.tv_nsec) / 1e6;
  return ms > INT_MAX ? INT_MAX : ms < 0 ? 0 : (int)ms;
}
static int cmpFala(const void *a, const void *b) {
  double x = ((const Fala *)a)->ini, y = ((const Fala *)b)->ini;
  return x < y ? -1 : x > y;
}
static int cmpD(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}
static int montarLinha(const LegendaDocumento *d, Linha *l) {
  int n = 0;
  const LegendaCue *v = legenda_documento_dados(d, &n);
  if (!v || n <= 0) return 1;
  l->v = malloc((size_t)n * sizeof *l->v);
  l->fins = malloc((size_t)n * sizeof *l->fins);
  if (!l->v || !l->fins) return 0;
  for (int i = 0; i < n; i++) if (autosync_fala(&v[i])) l->v[l->n++] = (Fala){ v[i].inicio, v[i].fim };
  qsort(l->v, (size_t)l->n, sizeof *l->v, cmpFala);
  int k = 0;   /* camadas ASS da mesma fala contam uma vez */
  for (int i = 0; i < l->n; i++) {
    if (k && l->v[i].ini - l->v[k - 1].ini < .01 && fabs(l->v[i].fim - l->v[k - 1].fim) < .01) continue;
    l->v[k++] = l->v[i];
  }
  l->n = k;
  for (int i = 0; i < k; i++) l->fins[i] = l->v[i].fim;
  qsort(l->fins, (size_t)k, sizeof *l->fins, cmpD);
  return 1;
}
/* Primeira fala com inicio >= t. */
static int apos(const Linha *l, double t) {
  int lo = 0, hi = l->n;
  while (lo < hi) { int m = (lo + hi) / 2; if (l->v[m].ini < t) lo = m + 1; else hi = m; }
  return lo;
}
static int temInicio(const Linha *l, double t, double tol) {
  int i = apos(l, t - tol);
  return i < l->n && l->v[i].ini <= t + tol;
}
static int temFim(const Linha *l, double t, double tol) {
  int lo = 0, hi = l->n;
  while (lo < hi) { int m = (lo + hi) / 2; if (l->fins[m] < t - tol) lo = m + 1; else hi = m; }
  return lo < l->n && l->fins[lo] <= t + tol;
}
/* 1 = a fala cai em cima; 0,5 = so uma ponta (fala dividida ou juntada pelo
 * outro autor); 0 = nao. Por acaso, num dialogo denso, a media e ~0,3. */
static double nota(const Conta *c, const AutoSyncMapa *m, int i) {
  double t = autosync_mapa_video(m, c->a.v[i].ini), f = autosync_mapa_video(m, c->a.v[i].fim);
  if (t <= AUTOSYNC_SEM_VIDEO / 2) return 0;
  if (c->estimado) return temInicio(&c->b, t, PL_TOL_EST);
  int x = temInicio(&c->b, t, PL_TOL), y = f > AUTOSYNC_SEM_VIDEO / 2 && temFim(&c->b, f, PL_TOL);
  return x && y ? 1 : x || y ? .5 : 0;
}
/* Outro atraso, perto daqui, explica MELHOR estas falas? Um corte de poucos
 * segundos num dialogo denso passa por acaso na conta de baixo; o atraso
 * verdadeiro daquele lado ganha dele. */
static int melhorPerto(const Conta *c, const AutoSyncMapa *m, int i, int dx, int n, double soma) {
  double tol = c->estimado ? PL_TOL_EST : PL_TOL;
  if (soma >= n) return 0;
  for (int g = 0; g < n && g < 4; g++) {
    double t = autosync_mapa_video(m, c->a.v[i + g * dx].ini);
    if (t <= AUTOSYNC_SEM_VIDEO / 2) continue;
    for (int j = apos(&c->b, t - PL_VIZ_SEG); j < c->b.n && c->b.v[j].ini <= t + PL_VIZ_SEG; j++) {
      double d = c->b.v[j].ini - t, s = 0;
      if (fabs(d) < .7) continue;
      for (int k = 0; k < n && s + (n - k) > soma; k++) {
        double x = autosync_mapa_video(m, c->a.v[i + k * dx].ini), y = autosync_mapa_video(m, c->a.v[i + k * dx].fim);
        int a = temInicio(&c->b, x + d, tol);
        s += c->estimado ? a : (a + temFim(&c->b, y + d, tol)) * .5;
      }
      if (s > soma) return 1;
    }
  }
  return 0;
}
/* As vizinhas da fala i (inclusive), andando em dx, caem em cima? As mais
 * perto pesam sozinhas; e nota so razoavel tem de durar o dobro de falas,
 * porque 8 seguidas perto de 0,75 acontecem por acaso (1 em ~10 mil). */
static int sustenta(const Conta *c, const AutoSyncMapa *m, int i, int dx, double p, int max) {
  double soma = 0, perto = 0;
  int n = 0;
  for (int k = i; n < max && k >= 0 && k < c->a.n && fabs(c->a.v[k].ini - p) <= PL_VIZ_SEG; k += dx, n++) {
    soma += nota(c, m, k);
    if (n < 4) perto = soma;
  }
  return n >= PL_VIZ_MIN && soma >= PL_VIZ_NOTA * n && perto >= PL_VIZ_PERTO * 4 && !melhorPerto(c, m, i, dx, n, soma) &&
         (max > PL_VIZINHAS || soma >= PL_VIZ_BOA * n || sustenta(c, m, i, dx, p, 2 * PL_VIZINHAS));
}
/* A fala i e a ponta de um lado da emenda: as 8 da ponta quase todas em cheio,
 * sem disputa com o mapa do outro lado, e a sequencia atras delas (16
 * falas) tambem. Uma ponta alem do corte e o erro que faz pular filme. */
static int ponta(const Conta *c, const AutoSyncMapa *m, const AutoSyncMapa *outro, int i, int dx) {
  double soma = 0;
  for (int k = 0; k < PL_PONTA; k++) {
    int j = i + k * dx;
    if (j < 0 || j >= c->a.n) return 0;
    double n = nota(c, m, j);
    if (n < (k ? .5 : 1) || (k < 2 && n <= nota(c, outro, j))) return 0;
    soma += n;
  }
  return soma >= PL_PONTA - .5 && sustenta(c, m, i, dx, c->a.v[i].ini, 2 * PL_VIZINHAS);
}
/* Corte a poucas falas dali: as primeiras ainda caem todas em cheio. */
static int firmes(const Conta *c, const AutoSyncMapa *m, int i, int dx, double p) {
  int q = c->estimado ? PL_FIRMES_EST : PL_FIRMES;
  for (; q > 0; q--, i += dx)
    if (i < 0 || i >= c->a.n || fabs(c->a.v[i].ini - p) > PL_VIZ_SEG || nota(c, m, i) < 1) return 0;
  return 1;
}
/* A velocidade de video mais perto da que o alinhador ajustou: o ajuste fino
 * torce a reta (1,0015) para engolir um salto pequeno. */
static double velocidade(double esc) {
  static const double reais[] = { 1, 24 / 23.976, 23.976 / 24, 25 / 24.0, 24 / 25.0, 25 / 23.976, 23.976 / 25 };
  double melhor = esc, dist = .0015;
  for (int i = 0; i < 7; i++)
    if (fabs(reais[i] - esc) < dist) { dist = fabs(reais[i] - esc); melhor = reais[i]; }
  return melhor;
}
/* Onde as 4 falas mais perto, andando em dx, poem o ponto na nova (mediana).
 * So pela velocidade: as ancoras do mapa ja teriam escondido o salto. */
static int preve(const Conta *c, const Lado *l, int i, int dx, double *med) {
  double v[4];
  int n = 0;
  for (int k = 0; k < PL_VIZINHAS && n < 4 && i >= 0 && i < c->a.n; k++, i += dx) {
    double t = autosync_mapa_video(l->m, c->a.v[i].ini), d = 1;
    if (t <= AUTOSYNC_SEM_VIDEO / 2) continue;
    for (int j = apos(&c->b, t - .9); j < c->b.n && c->b.v[j].ini <= t + .9; j++)
      if (fabs(c->b.v[j].ini - t) < fabs(d)) d = c->b.v[j].ini - t;
    if (fabs(d) < 1) v[n++] = t + d - l->esc * (c->a.v[i].ini - c->p->ponto);
  }
  if (n < 4) return 0;
  qsort(v, 4, sizeof *v, cmpD);
  *med = (v[1] + v[2]) / 2;
  return 1;
}
/* As falas de antes e as de depois discordam do lugar do ponto por pouco: ha
 * dois cortes que quase se anulam no mesmo silencio (a antiga perdeu 5 s, a
 * nova perdeu 6 logo depois). Entre eles o mapa erra o corte inteiro. */
static int degrau(const Conta *c, const Lado *antes, const Lado *depois, int ip) {
  double x, y;
  return preve(c, antes, ip - 1, -1, &x) && preve(c, depois, ip, 1, &y) && fabs(y - x) > PL_DEGRAU;
}
/* O mapa atravessa o ponto: as falas dos dois lados obedecem a ele. Um lado
 * pode ser curto, nunca os dois. */
static int atravessa(const Conta *c, const Lado *l, int ip) {
  const AutoSyncMapa *m = l->m;
  double p = c->p->ponto;
  if (autosync_mapa_video(m, p) <= AUTOSYNC_SEM_VIDEO / 2) return 0;
  int a = sustenta(c, m, ip - 1, -1, p, PL_VIZINHAS), d = sustenta(c, m, ip, 1, p, PL_VIZINHAS);
  return ((a && d) || (a && firmes(c, m, ip, 1, p)) || (d && firmes(c, m, ip - 1, -1, p))) && !degrau(c, l, l, ip);
}
/* Duas falas alem do corte podem casar por acaso; so com o inicio, tres. */
static int margemDe(const Conta *c) { return c->estimado ? 4 : 3; }
/* O ritmo das falas [i0,i1] (em t[], s) aparece em outro lugar da linha l? */
static int repete(const Conta *c, const Linha *l, const double *t, const double *f, int n) {
  double tol = c->estimado ? PL_TOL_EST : PL_TOL;
  for (int g = 0; g < n; g += n > 4 ? n / 4 : 1)      /* a guia pode faltar la: tenta 4 */
    for (int j = 0; j < l->n; j++) {
      double d = l->v[j].ini - t[g], soma = 0;
      if (fabs(d) < 3) continue;                       /* o proprio lugar */
      for (int i = 0; i < n && soma + (n - i) >= PL_VIZ_NOTA * n; i++) {
        int x = temInicio(l, t[i] + d, tol), y = c->estimado ? x : temFim(l, f[i] + d, tol);
        soma += (x + y) * .5;
      }
      if (soma >= PL_VIZ_NOTA * n) return 1;
    }
  return 0;
}
/* Cena que se repete (o mesmo dia outra vez), na nova ou na antiga: o ritmo
 * nao diz em qual das vezes a pessoa estava. */
static int unico(const Conta *c, const AutoSyncMapa *m, int i0, int i1) {
  double t[2 * PL_UNICO], f[2 * PL_UNICO], s[2 * PL_UNICO], e[2 * PL_UNICO];
  int n = 0;
  if (i0 < 0) i0 = 0;
  for (int i = i0; i <= i1 && i < c->a.n && n < 2 * PL_UNICO; i++) {
    double x = autosync_mapa_video(m, c->a.v[i].ini), y = autosync_mapa_video(m, c->a.v[i].fim);
    if (x <= AUTOSYNC_SEM_VIDEO / 2 || y <= AUTOSYNC_SEM_VIDEO / 2) continue;
    t[n] = x; f[n] = y; s[n] = c->a.v[i].ini; e[n++] = c->a.v[i].fim;
  }
  return n >= PL_VIZ_MIN && !repete(c, &c->b, t, f, n) && !repete(c, &c->a, s, e, n);
}
/* As falas antigas [i0,i1] que faltam ali estao em outro lugar da nova? */
static int cenaMudou(const Conta *c, const AutoSyncMapa *m, int i0, int i1, int ip) {
  double t[2 * PL_UNICO], f[2 * PL_UNICO], esc = 1;
  int n = 0;
  if (i0 > 0) {   /* so a velocidade importa: o lugar e o que se procura */
    double u = autosync_mapa_video(m, c->a.v[i0 - 1].ini), v = autosync_mapa_video(m, c->a.v[i0 - 1].fim);
    if (u > AUTOSYNC_SEM_VIDEO / 2 && v > u) esc = (v - u) / (c->a.v[i0 - 1].fim - c->a.v[i0 - 1].ini);
  }
  if (ip - PL_UNICO > i0) i0 = ip - PL_UNICO;
  for (int i = i0; i <= i1 && i < c->a.n && n < 2 * PL_UNICO; i++) { t[n] = c->a.v[i].ini * esc; f[n++] = c->a.v[i].fim * esc; }
  return n >= PL_VIZ_MIN && repete(c, &c->b, t, f, n);
}
static double silencio(const Conta *c, int ip) {
  return ip > 0 && ip < c->a.n ? c->a.v[ip].ini - c->a.v[ip - 1].fim : 0;
}
/* O mapa aceito pode ter a propria emenda, e ela pode estar errada por uma ou
 * duas falas (ou cair no silencio, sem lado certo). Colado nela, vale uma fala
 * segura antes. 0 = teria de voltar demais. */
static int naEmenda(const Conta *c, const AutoSyncMapa *m, double conf, int ip, double *t, int *emenda) {
  double p = c->p->ponto;
  int g = margemDe(c);
  *t = autosync_mapa_video(m, p);
  for (int j = ip - 2 - g; j <= ip + g; j++) {
    if (j < 0 || j + 1 >= c->a.n) continue;
    double f = c->a.v[j].ini, i = c->a.v[j + 1].ini;
    double tf = autosync_mapa_video(m, f), ti = autosync_mapa_video(m, i);
    if (tf <= AUTOSYNC_SEM_VIDEO / 2) continue;
    if (ti > AUTOSYNC_SEM_VIDEO / 2 && fabs(ti - tf - (i - f)) <= 1 + .06 * (i - f)) continue;
    int k = j - g;       /* a ultima fala segura antes da emenda */
    if (k < 1) return 0;
    if (p <= c->a.v[k - 1].fim) return 1;
    int q = j + 1;       /* a primeira depois dela */
    while (q < c->a.n && autosync_mapa_video(m, c->a.v[q].ini) <= AUTOSYNC_SEM_VIDEO / 2) q++;
    if (q + g < c->a.n && p >= c->a.v[q + g].ini) return 1;
    if (conf < PL_EMENDA_CONF || silencio(c, ip) > PL_EMENDA_SILENCIO || (q - j > 3 && cenaMudou(c, m, j + 1, q - 1, ip))) return 0;
    double s = fmin(p, c->a.v[k].ini);
    *t = autosync_mapa_video(m, s); *emenda = 1;
    return *t > AUTOSYNC_SEM_VIDEO / 2 && p - s <= PL_EMENDA_VOLTA;
  }
  return 1;
}
/* Alinha as falas antigas de [de,ate] contra a linha nova. lado->m fica
 * preenchido so quando o motor aceita com a confianca pedida. */
static PontoLegMotivo alinhar(const Conta *c, double de, double ate, Lado *lado, AutoSyncMotivo *motor) {
  int n = 0, k = 0;
  const LegendaCue *v = legenda_documento_dados(c->p->antiga, &n);
  const LegendaDocumentoInfo *ai = legenda_documento_info(c->p->antiga);
  int i0 = 0;
  while (i0 < n && v[i0].inicio < de) i0++;
  while (i0 + k < n && v[i0 + k].inicio <= ate) k++;
  lado->falas = k;
  if (k <= 0) { *motor = AUTOSYNC_SPARSE; return PONTOLEG_POUCAS_FALAS; }
  LegendaDocumentoInfo info = { .sessao = ai->sessao, .flags = LEGENDA_DOC_COMPLETO };
  /* Duracao zero de proposito: o motor recusa duracoes diferentes. */
  memcpy(info.idioma, ai->idioma, sizeof info.idioma);
  LegendaDocumento *doc = legenda_documento_de_cues(v + i0, k, &info);
  if (!doc) return PONTOLEG_MEMORIA;
  AutoSyncConfig cfg = autosync_config(AUTOSYNC_QUICK);
  int resta = c->orcamento - passou(c);
  if (resta < 1) { legenda_documento_liberar(doc); return PONTOLEG_PRAZO; }
  cfg.orcamentoMs = resta < 20000 ? resta : 20000;
  AutoSyncResultado r = autosync_alinhar(doc, c->nova, &cfg, c->p->cancelar, c->p->usuario, &lado->m);
  legenda_documento_liberar(doc);
  *motor = r.motivo;
  lado->conf = r.confianca; lado->cob = r.cobertura; lado->esc = velocidade(r.escala);
  if (r.motivo == AUTOSYNC_SESSION_CHANGED) return PONTOLEG_CANCELADO;
  if (r.motivo == AUTOSYNC_BUDGET) return PONTOLEG_PRAZO;
  if (r.motivo == AUTOSYNC_MEMORY) return PONTOLEG_MEMORIA;
  if (r.estado != AUTOSYNC_ACCEPTED) {
    /* A linha NOVA curta ou de letreiros nao melhora com outro pedaco. */
    if (r.referenciaInvalida) return PONTOLEG_SEM_LINHA;
    return r.motivo == AUTOSYNC_SPARSE ? PONTOLEG_POUCAS_FALAS : PONTOLEG_SEM_CASAMENTO;
  }
  if (r.confianca < PL_CONF) {
    autosync_mapa_liberar(lado->m); lado->m = NULL;
    *motor = AUTOSYNC_LOW_CONFIDENCE;
    return PONTOLEG_INCERTO;
  }
  return PONTOLEG_OK;
}
static int longe(const PontoLegPedido *p, double t) {
  return !(t >= 0 && t < p->durNova && fabs(t - p->ponto) <= fabs(p->durNova - p->durAntiga) + PL_FOLGA);
}
static double media(const Conta *c, const AutoSyncMapa *m, int i0, int i1) {
  double soma = 0;
  for (int i = i0; i <= i1; i++) soma += nota(c, m, i);
  return i1 >= i0 ? soma / (i1 - i0 + 1) : 0;
}
/* Corte perto do ponto: `lx` e o lado de antes, `ly` o de depois. */
static int emendar(const Conta *c, const Lado *lx, const Lado *ly, int ip, double *t, int *emenda) {
  const AutoSyncMapa *x = lx->m, *y = ly->m;
  double p = c->p->ponto, tx = autosync_mapa_video(x, p), ty = autosync_mapa_video(y, p);
  /* Dois pedacos sem nada em comum dao o mesmo lugar: nao ha corte. As falas
   * daqui estao longe (silencio) e ainda assim tem de obedecer: cena trocada
   * de ordem tambem soma zero. */
  if (tx > AUTOSYNC_SEM_VIDEO / 2 && ty > AUTOSYNC_SEM_VIDEO / 2 && fabs(tx - ty) <= 1) {
    if (!sustenta(c, x, ip - 1, -1, p, PL_VIZINHAS) || !sustenta(c, y, ip, 1, p, PL_VIZINHAS) ||
        !unico(c, x, ip - PL_UNICO, ip - 1) || !unico(c, y, ip, ip + PL_UNICO - 1) || degrau(c, lx, ly, ip)) return 0;
    *t = fmin(tx, ty);
    return 1;
  }
  int lo = ip - PL_EMENDA_FALAS, hi = ip + PL_EMENDA_FALAS, ult = -1, pri = -1;
  int margem = margemDe(c);
  if (lo < 0) lo = 0;
  if (hi > c->a.n - 1) hi = c->a.n - 1;
  for (int i = hi; i >= lo && ult < 0; i--)
    if (ponta(c, x, y, i, -1)) ult = i;
  for (int i = lo; i <= hi && pri < 0; i++)
    if (ponta(c, y, x, i, 1)) pri = i;
  if (ult < margem + 1 || pri < 0 || pri + margem >= c->a.n || ult >= pri) return 0;
  double fx = autosync_mapa_video(x, c->a.v[ult].fim), iy = autosync_mapa_video(y, c->a.v[pri].ini);
  if (fx <= AUTOSYNC_SEM_VIDEO / 2 || iy <= AUTOSYNC_SEM_VIDEO / 2 || iy < fx - 1) return 0;
  /* Falas antigas soltas entre as duas: so vale como "cena que falta" se na
   * fonte nova nao sobra la video nem fala por explicar. */
  if (pri - ult > 3 && (iy - fx > PL_EMENDA_VAO || apos(&c->b, iy - 1) - apos(&c->b, fx + 1) > PL_EMENDA_SOLTAS)) return 0;
  /* "Falta" de verdade, ou so mudou de lugar? */
  if (pri - ult > 3 && cenaMudou(c, x, ult + 1, pri - 1, ip)) return 0;
  if (!unico(c, x, ult - 2 * PL_UNICO + 1, ult) || !unico(c, y, pri, pri + 2 * PL_UNICO - 1)) return 0;
  if (p <= c->a.v[ult - margem].fim && media(c, x, ip, ult - 1) >= PL_EMENDA_NOTA) *t = tx;
  else if (p >= c->a.v[pri + margem].ini && media(c, y, pri + 1, ip - 1) >= PL_EMENDA_NOTA) *t = ty;
  else {
    /* Falta uma cena quase muda: sumiu ou mudou de lugar, nao ha como saber. */
    if (tx - ty > PL_EMENDA_VOLTA && pri - ult <= PL_VIZ_MIN) return 0;
    double s = fmin(p, c->a.v[ult - margem].ini);
    *t = autosync_mapa_video(x, s); *emenda = 1;
    /* O que se reve e o menor dos dois vaos: o antigo ate o ponto (cena a
     * mais na nova) ou o novo ate a volta das falas (cena que falta nela). */
    if (fmin(p - s, fmax(ty, autosync_mapa_video(y, c->a.v[pri + margem].ini)) - *t) > PL_EMENDA_VOLTA) return 0;
  }
  return *t > AUTOSYNC_SEM_VIDEO / 2;
}
static int linhaServe(const LegendaDocumentoInfo *i) {
  return i && (i->flags & LEGENDA_DOC_COMPLETO) &&
         !(i->flags & (LEGENDA_DOC_JANELA | LEGENDA_DOC_FORCED | LEGENDA_DOC_SINAIS));
}

PontoLegResultado pontoleg_achar(const PontoLegPedido *p) {
  PontoLegResultado r = { .motivo = PONTOLEG_INVALIDO, .motor = AUTOSYNC_INVALID_ARGUMENT };
  Conta c = { .p = p };
  Lado l[3] = { { 0 } };
  LegendaDocumento *copia = NULL;
  clock_gettime(CLOCK_MONOTONIC, &c.inicio);
  if (!p || !isfinite(p->ponto) || !isfinite(p->durAntiga) || !isfinite(p->durNova) || p->durAntiga <= 0 ||
      p->durNova <= 0 || p->ponto < 0 || p->ponto > p->durAntiga || p->orcamentoMs < 0) return r;
  c.orcamento = p->orcamentoMs ? p->orcamentoMs : 4000;
  const LegendaDocumentoInfo *ai = legenda_documento_info(p->antiga), *bi = legenda_documento_info(p->nova);
  if (!linhaServe(ai) || !linhaServe(bi) || ai->sessao != bi->sessao || p->antiga == p->nova) {
    r.motivo = PONTOLEG_SEM_LINHA; r.motor = AUTOSYNC_NO_REFERENCE; return r;
  }
  c.estimado = ((ai->flags | bi->flags) & LEGENDA_DOC_FIM_ESTIMADO) != 0;
  c.nova = p->nova;
  if (!montarLinha(p->antiga, &c.a) || !montarLinha(p->nova, &c.b)) { r.motivo = PONTOLEG_MEMORIA; goto fim; }
  if (c.estimado && !(bi->flags & LEGENDA_DOC_FIM_ESTIMADO)) {
    /* O motor so olha a marca da referencia; aqui quem inventou foi a antiga. */
    int n = 0;
    const LegendaCue *v = legenda_documento_dados(p->nova, &n);
    LegendaDocumentoInfo info = *bi;
    info.flags |= LEGENDA_DOC_FIM_ESTIMADO;
    copia = legenda_documento_de_cues(v, n, &info);
    if (!copia) { r.motivo = PONTOLEG_MEMORIA; goto fim; }
    c.nova = copia;
  }
  int ip = apos(&c.a, p->ponto), usado = -1;   /* a primeira fala depois do ponto */
  double t = 0;
  if (silencio(&c, ip) > PL_SILENCIO) {
    r.motivo = PONTOLEG_POUCAS_FALAS; r.motor = AUTOSYNC_SPARSE; goto fim;
  }
  static const double de[3] = { -PL_TRECHO, -2 * PL_TRECHO, 0 }, ate[3] = { PL_TRECHO, 0, 2 * PL_TRECHO };
  PontoLegMotivo pior = PONTOLEG_POUCAS_FALAS;
  for (int k = 0; k < 3 && usado < 0; k++) {
    PontoLegMotivo m = alinhar(&c, p->ponto + de[k], p->ponto + ate[k], &l[k], &r.motor);
    if (m == PONTOLEG_CANCELADO || m == PONTOLEG_PRAZO || m == PONTOLEG_MEMORIA || m == PONTOLEG_SEM_LINHA) {
      r.motivo = m; goto fim;
    }
    if (m == PONTOLEG_OK) {
      if (atravessa(&c, &l[k], ip) && unico(&c, l[k].m, ip - PL_UNICO, ip + PL_UNICO - 1)) {
        if (!naEmenda(&c, l[k].m, l[k].conf, ip, &t, &r.emenda)) { r.motivo = PONTOLEG_INCERTO; goto fim; }
        usado = k;
      } else m = PONTOLEG_INCERTO;
    }
    if (m > pior) pior = m;   /* o motivo de quem chegou mais longe */
  }
  if (usado < 0 && l[1].m && l[2].m && fmin(l[1].conf, l[2].conf) >= PL_EMENDA_CONF &&
      silencio(&c, ip) <= PL_EMENDA_SILENCIO && emendar(&c, &l[1], &l[2], ip, &t, &r.emenda)) usado = 3;
  if (usado < 0) { r.motivo = pior; goto fim; }
  r.trecho = usado + 1;
  if (usado == 3) {
    r.falas = l[1].falas + l[2].falas;
    r.confianca = fmin(l[1].conf, l[2].conf); r.cobertura = fmin(l[1].cob, l[2].cob);
  } else { r.falas = l[usado].falas; r.confianca = l[usado].conf; r.cobertura = l[usado].cob; }
  if (longe(p, t)) { r.motivo = PONTOLEG_LONGE; goto fim; }
  /* As contas depois do ultimo alinhamento tambem obedecem ao teto. */
  if (p->cancelar && p->cancelar(p->usuario)) { r.motivo = PONTOLEG_CANCELADO; goto fim; }
  if (passou(&c) >= c.orcamento) { r.motivo = PONTOLEG_PRAZO; goto fim; }
  r.aceito = 1; r.motivo = PONTOLEG_OK; r.motor = AUTOSYNC_OK;
  r.ponto = t; r.destino = fmax(0, t - PONTOLEG_RECUO);
fim:
  if (!r.aceito) r.emenda = 0;
  for (int k = 0; k < 3; k++) autosync_mapa_liberar(l[k].m);
  legenda_documento_liberar(copia);
  free(c.a.v); free(c.a.fins); free(c.b.v); free(c.b.fins);
  r.tempoMs = passou(&c);
  return r;
}
