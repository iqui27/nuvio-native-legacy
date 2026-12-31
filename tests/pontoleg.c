// O PONTO PELA LEGENDA: contratos do motor e corpus sintetico com verdade.
//
// Nenhum texto real. Um filme-mestre de falas gera DUAS leituras (autores com
// ruido, faltas e divisoes proprias), cada uma com seus cortes, atraso e
// velocidade. O ponto e sorteado na antiga e a verdade na nova e conhecida.
//   certo   aceitou a ate 1 s da mesma cena (ponto em cima do corte: um dos lados)
//   emenda  o ponto esta num corte: a volta cai antes dele (o motor marca),
//           revendo no maximo 20 s do filme, ou dentro da cena que a nova
//           pos no lugar da que falta
//   recusou nao respondeu
//   ERRADO  qualquer outra resposta, ou resposta onde so cabe recusar
// Argumentos: <sementes por caso> [v]. Falha com UM errado.
#include "pontoleg.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
void ialegtrad_alimentar(const char *corpo, const char *idioma, double dur) { (void)corpo; (void)idioma; (void)dur; }
const char *i18n(const char *t) { return t; }
char *rede_baixar_bin(const char *url, int s, long *n) { (void)url; (void)s; (void)n; return NULL; }

static unsigned long long semente;
static double unif(void) {
  semente = semente * 6364136223846793005ULL + 1442695040888963407ULL;
  return (double)(semente >> 11) / 9007199254740992.0;
}
static double entre(double a, double b) { return a + (b - a) * unif(); }
static double normal(void) { return sqrt(-2 * log(unif() + 1e-12)) * cos(6.283185307179586 * unif()); }
static double expo(double m) { return -log(unif() + 1e-12) * m; }

typedef struct { double ini, fim; } Ev;
typedef struct { Ev *v; int n, cap; } Evs;
static void por(Evs *e, double a, double b) {
  if (e->n == e->cap) { e->cap = e->cap ? e->cap * 2 : 1024; e->v = realloc(e->v, (size_t)e->cap * sizeof *e->v); assert(e->v); }
  e->v[e->n++] = (Ev){ a, b };
}
static int cmpEv(const void *a, const void *b) { double x = ((const Ev *)a)->ini, y = ((const Ev *)b)->ini; return x < y ? -1 : x > y; }
static void falar(Evs *e, double t, double ate, double dens) {
  while (t < ate) {
    int falas = 8 + (int)(unif() * 40 * dens);
    for (int i = 0; i < falas && t < ate; i++) {
      double d = fmin(7, fmax(.7, exp(log(2.3) + .45 * normal())));
      por(e, t, t + d);
      t += d + fmin(8, .12 + expo(1.1));
    }
    t += 8 + expo(35 / dens);
  }
}
static const char *const silabas[] = { "ka", "lo", "mi", "ra", "te", "su", "no", "vi", "da", "pe", "zo", "ri", "fa", "gu", "be", "xi" };
static LegendaDocumento *documento(const Evs *e, const char *idioma, unsigned flags) {
  LegendaCue *v = calloc((size_t)(e->n ? e->n : 1), sizeof *v); assert(v);
  for (int i = 0; i < e->n; i++) {
    v[i].inicio = e->v[i].ini; v[i].fim = e->v[i].fim; v[i].cor = -1; v[i].posX = v[i].posY = -1; v[i].ordem = i;
    for (int k = 0; k < 9; k++) strcat(v[i].texto, silabas[(int)(unif() * 16)]);
  }
  LegendaDocumentoInfo info = { .sessao = 7, .flags = flags };
  snprintf(info.idioma, sizeof info.idioma, "%s", idioma);
  snprintf(info.identidade, sizeof info.identidade, "%s-%d", idioma, e->n);
  LegendaDocumento *d = legenda_documento_de_cues(v, e->n, &info);
  free(v); return d;
}

// --- uma montagem do filme --------------------------------------------------------
#define NCORTES 6
typedef struct { double m[NCORTES], len[NCORTES]; int n; double off, esc; } Versao;
static double tempo(const Versao *v, double m) {
  double t = m;
  for (int i = 0; i < v->n; i++) if (m > v->m[i]) t -= fmin(m - v->m[i], v->len[i]);
  return t * v->esc + v->off;
}
static int falta(const Versao *v, double m) {
  for (int i = 0; i < v->n; i++) if (m >= v->m[i] && m < v->m[i] + v->len[i]) return 1;
  return 0;
}
static double mestre(const Versao *v, double t) {   // inversa, por bissecao
  double a = -1000, b = 40000;
  for (int i = 0; i < 80; i++) { double m = (a + b) / 2; if (tempo(v, m) <= t) a = m; else b = m; }
  return a;
}
static void cortar(Versao *v, double m, double len) { if (v->n < NCORTES) { v->m[v->n] = m; v->len[v->n++] = len; } }

typedef struct { double ri, rf, falta, junta, divide, extra; int est; } Autor;
static Evs ler(const Evs *f, const Versao *v, const Autor *a, double durM) {
  Evs e = { 0 };
  for (int i = 0; i < f->n; i++) {
    Ev x = f->v[i];
    if (falta(v, x.ini) || unif() < a->falta) continue;
    if (i + 1 < f->n && f->v[i + 1].ini - x.fim < .5 && !falta(v, f->v[i + 1].ini) && unif() < a->junta) x.fim = f->v[++i].fim;
    double s = tempo(v, x.ini) + normal() * a->ri, t = tempo(v, x.fim) + normal() * a->rf;
    if (s < .1) continue;
    if (t < s + .4) t = s + .4;
    if (t - s > 2.5 && unif() < a->divide) { double k = (s + t) / 2; por(&e, s, k - .04); por(&e, k + .04, t); }
    else por(&e, s, t);
  }
  int n = e.n;
  for (int k = 0; k < n * a->extra; k++) { double t = entre(30, tempo(v, durM) - 30); por(&e, t, t + .8 + unif() * 2); }
  qsort(e.v, (size_t)e.n, sizeof *e.v, cmpEv);
  // indice sem duracao: fim = a proxima fala ou 4 s (LR_IDX_FIM_MAX)
  if (a->est) for (int i = 0; i < e.n; i++) {
    double fim = e.v[i].ini + 4;
    if (i + 1 < e.n) fim = fmin(fim, e.v[i + 1].ini - .05);
    e.v[i].fim = fmax(fim, e.v[i].ini + .3);
  }
  return e;
}

// --- casos ------------------------------------------------------------------------
enum { P_LIVRE, P_ANTES, P_DENTRO, P_DEPOIS };
enum { NORMAL, ALHEIO, ALHEIO_DUR, EPISODIO, POUCAS, QUASE_MUDO, METRONOMO, BLOCO, BLOCO_CORTADO, MUITOS, RETALHO, FORA_ORDEM, OPOSTOS };
typedef struct {
  const char *nome; int tipo, ponto;
  double cn0, cn1;          // corte so na nova (cena que ela nao tem), s
  double ca0, ca1;          // cena que so a nova tem
  double longe;             // 1: os cortes ficam a mais de 700 s do ponto
  double off, esc;
  int idiomas, est;         // est: 1 antiga, 2 nova, 3 as duas
  double ruido, divide, extra, falta;
  int recusar;
} Caso;
static const Caso casos[] = {
  { .nome = "mesma montagem +8s", .off = 8 },
  { .nome = "atraso -25s", .off = -25 },
  { .nome = "atraso +95s", .off = 95 },
  { .nome = "PAL 25->23.976", .esc = 25 / 23.976 },
  { .nome = "PAL 23.976->25", .esc = 23.976 / 25 },
  { .nome = "24->23.976 -12s", .esc = 24 / 23.976, .off = -12 },
  { .nome = "corte bem antes", .cn0 = 20, .cn1 = 400, .longe = 1, .ponto = P_DEPOIS },
  { .nome = "corte bem depois", .cn0 = 20, .cn1 = 400, .longe = 1, .ponto = P_ANTES },
  { .nome = "corte 0-90s antes", .cn0 = 5, .cn1 = 240, .ponto = P_DEPOIS },
  { .nome = "corte 0-90s depois", .cn0 = 5, .cn1 = 240, .ponto = P_ANTES },
  { .nome = "corte curto 1-8s antes", .cn0 = 1, .cn1 = 8, .ponto = P_DEPOIS },
  { .nome = "corte curto 1-8s depois", .cn0 = 1, .cn1 = 8, .ponto = P_ANTES },
  { .nome = "cena ausente 10-300s", .cn0 = 10, .cn1 = 300, .ponto = P_DENTRO },
  { .nome = "cena a mais 0-90s antes", .ca0 = 5, .ca1 = 240, .ponto = P_DEPOIS },
  { .nome = "cena a mais 0-90s depois", .ca0 = 5, .ca1 = 240, .ponto = P_ANTES },
  { .nome = "PAL + corte antes", .esc = 25 / 23.976, .cn0 = 10, .cn1 = 240, .ponto = P_DEPOIS },
  { .nome = "cena trocada", .cn0 = 20, .cn1 = 150, .ca0 = 20, .ca1 = 150, .ponto = P_DENTRO },
  { .nome = "cinco cortes no filme", .tipo = MUITOS, .cn0 = 5, .cn1 = 90 },
  { .nome = "cortes a cada ~2 min", .tipo = RETALHO, .cn0 = 5, .cn1 = 60 },
  { .nome = "cenas fora de ordem", .tipo = FORA_ORDEM },
  // a antiga perdeu 2-9 s antes do ponto e a nova quase o mesmo depois, tudo no
  // mesmo silencio: as falas dos dois lados quase voltam ao mesmo atraso
  { .nome = "cortes opostos no silencio", .tipo = OPOSTOS },
  { .nome = "dois idiomas", .off = 6, .idiomas = 1, .ruido = 2, .divide = .15, .falta = .05 },
  { .nome = "dois idiomas + corte", .idiomas = 1, .ruido = 2, .divide = .15, .falta = .05, .cn0 = 10, .cn1 = 240, .ponto = P_DEPOIS },
  { .nome = "dois idiomas, div. 50%", .off = 6, .idiomas = 1, .ruido = 2, .divide = .5, .falta = .08 },
  { .nome = "autor muito solto", .off = 6, .idiomas = 1, .ruido = 5, .divide = .2, .falta = .08 },
  { .nome = "SDH 15% a mais", .off = -4, .extra = .15 },
  { .nome = "fins estimados, antiga", .off = 5, .est = 1 },
  { .nome = "fins estimados, nova", .off = 5, .est = 2 },
  { .nome = "fins estimados, as duas", .off = 5, .est = 3 },
  { .nome = "fins est. + corte antes", .est = 3, .cn0 = 5, .cn1 = 240, .ponto = P_DEPOIS },
  { .nome = "filme de pouca fala", .tipo = QUASE_MUDO, .off = 7 },
  { .nome = "bloco repetido nos dois", .tipo = BLOCO, .off = 5 },
  { .nome = "bloco repetido, 1 cortado", .tipo = BLOCO_CORTADO },
  { .nome = "menos de 20 falas", .tipo = POUCAS, .recusar = 1 },
  { .nome = "falas em metronomo", .tipo = METRONOMO, .off = 30, .recusar = 1 },
  { .nome = "outro filme", .tipo = ALHEIO, .recusar = 1 },
  { .nome = "outro filme, mesma dur.", .tipo = ALHEIO_DUR, .recusar = 1 },
  { .nome = "outro episodio, 90s iguais", .tipo = EPISODIO, .recusar = 1 },
};
#define NCASOS ((int)(sizeof casos / sizeof *casos))
typedef struct { LegendaDocumento *a, *b; double p, dA, dB, certo, antes, piso, teto, trocaS, trocaL; } Par;

// cenas fora de ordem: [s,s+L) e [s+L,s+2L) trocam de lugar
static double trocado(const Par *q, double x) {
  double s = q->trocaS, L = q->trocaL;
  return x >= s && x < s + L ? x + L : x >= s + L && x < s + 2 * L ? x - L : x;
}
// A volta caiu no que a pessoa viu nos ultimos 20 s antes do ponto? (o corte
// colado no ponto e igual ao de uma cena a mais: nada do filme e pulado)
static int visto(const Par *q, double t) {
  for (double o = q->p - 21; q->trocaL > 0 && o <= q->p; o += .1) if (fabs(trocado(q, o) - t) <= .2) return 1;
  return 0;
}
static void montar(const Caso *c, Par *q) {
  double durM = c->tipo == EPISODIO ? entre(1300, 2600) : entre(5000, 8400), dens = 1;
  Evs f = { 0 }, g = { 0 };
  if (c->tipo == METRONOMO) for (double t = 30; t < durM - 30; t += 5) por(&f, t, t + 2);
  else if (c->tipo == POUCAS) for (double t = 60; t < durM - 60; t += entre(60, 110)) por(&f, t, t + 2);
  else if (c->tipo == QUASE_MUDO) {
    // ilhas de 6 a 15 falas a cada ~70 s
    for (double t = 40; t < durM - 60; t += 30 + expo(40)) for (int k = 6 + (int)(unif() * 10); k > 0; k--) { double d = entre(.8, 3.5); por(&f, t, t + d); t += d + .1 + expo(1.5); }
  } else falar(&f, 20 + unif() * 60, durM - 40, dens);
  double foco = entre(.25, .75) * durM, blocoDelta = 0;
  if (c->tipo == BLOCO || c->tipo == BLOCO_CORTADO) {
    // 15 min de falas que voltam iguais mais tarde (o mesmo dia outra vez)
    double b0 = entre(500, durM * .3), L = 900; blocoDelta = entre(1200, durM - b0 - L - 200);
    int n = 0; Evs h = { 0 };
    for (int i = 0; i < f.n; i++) if (f.v[i].ini < b0 + blocoDelta || f.v[i].ini > b0 + blocoDelta + L) f.v[n++] = f.v[i];
    f.n = n;
    for (int i = 0; i < n; i++) if (f.v[i].ini >= b0 && f.v[i].ini < b0 + L) por(&h, f.v[i].ini + blocoDelta, f.v[i].fim + blocoDelta);
    for (int i = 0; i < h.n; i++) por(&f, h.v[i].ini, h.v[i].fim);
    free(h.v); qsort(f.v, (size_t)f.n, sizeof *f.v, cmpEv);
    foco = b0 + entre(0, L) + (unif() < .5 ? blocoDelta : 0);
  }
  if (c->tipo == OPOSTOS) {
    int n = 0;
    for (int i = 0; i < f.n; i++) if (f.v[i].fim < foco - 50 || f.v[i].ini > foco + 40) f.v[n++] = f.v[i];
    f.n = n;
  }
  Versao A = { .esc = 1 }, B = { .esc = c->esc ? c->esc : 1, .off = c->off };
  if (c->off < 0 && c->off > -30) B.off = c->off;
  double cn = c->cn1 ? entre(c->cn0, c->cn1) : 0, ca = c->ca1 ? entre(c->ca0, c->ca1) : 0;
  double m = foco, d = c->longe ? entre(700, 1500) : entre(0, 90);
  if (c->tipo == MUITOS) for (int k = 0; k < 5; k++) cortar(unif() < .5 ? &A : &B, durM * (k + entre(.2, .8)) / 5, entre(c->cn0, c->cn1));
  else if (c->tipo == RETALHO) for (int k = -3; k < 3; k++) cortar(&B, foco + k * 130 + entre(0, 60), entre(c->cn0, c->cn1));
  else if (c->tipo == OPOSTOS) {
    double x = entre(2, 9);
    cortar(&A, foco - 40, x); cortar(&B, foco + 15, x + (unif() < .5 ? -1 : 1) * entre(.6, 1));
  }
  else if (c->tipo == BLOCO_CORTADO) { double b = foco > blocoDelta + 400 && unif() < .5 ? foco - 100 : foco + 200; cortar(&B, b, entre(300, 900)); }
  else {
    double m0 = foco;
    if (cn) cortar(&B, m0, cn);
    if (ca) cortar(&A, m0 + (cn ? cn : 0), ca);   // so a nova tem
    double fim = m0 + (cn ? cn : ca);
    if (c->ponto == P_DENTRO) m = m0 + unif() * cn;
    else if (c->ponto == P_ANTES) m = m0 - d;
    else if (c->ponto == P_DEPOIS) m = fim + d;
  }
  q->trocaS = q->trocaL = 0;
  double pA = tempo(&A, m);
  if (pA < 130) pA = 130;
  if (pA > tempo(&A, durM) * .95) pA = tempo(&A, durM) * .95;
  m = mestre(&A, pA);
  double r = c->ruido ? c->ruido : 1, fl = c->falta ? c->falta : .03;
  Autor aA = { .04 * r, .08 * r, fl, .03, c->divide, 0, c->est & 1 }, aB = { .05 * r, .10 * r, fl, .03, c->divide / 2, c->extra, c->est >> 1 };
  Evs ea = ler(&f, &A, &aA, durM), eb;
  if (c->tipo == ALHEIO || c->tipo == ALHEIO_DUR || c->tipo == EPISODIO) {
    double d2 = c->tipo == ALHEIO ? entre(4500, 9000) : durM, ab = c->tipo == EPISODIO ? 110 : 0;
    for (int i = 0; ab && i < f.n && f.v[i].ini < ab; i++) por(&g, f.v[i].ini, f.v[i].fim);
    falar(&g, ab + 20 + unif() * 60, d2 - 40, 1);
    eb = ler(&g, &B, &aB, d2); q->dB = d2;
    if (c->tipo == EPISODIO) pA = entre(130, 400);
  } else if (c->tipo == FORA_ORDEM) {
    // duas cenas de ~3 min perto do ponto trocam de lugar na nova
    double L = entre(120, 240), s = foco - entre(0, 2 * L);
    q->trocaS = s; q->trocaL = L;
    for (int i = 0; i < f.n; i++) { double x = f.v[i].ini, k = trocado(q, x) - x; por(&g, x + k, f.v[i].fim + k); }
    qsort(g.v, (size_t)g.n, sizeof *g.v, cmpEv);
    eb = ler(&g, &B, &aB, durM); q->dB = durM + 5;
    m = trocado(q, m);
  } else { eb = ler(&f, &B, &aB, durM); q->dB = tempo(&B, durM); }
  q->dA = tempo(&A, durM); q->p = pA; q->certo = tempo(&B, m);
  // ponto em cima do corte (menos de 1 s depois): os dois lados sao a mesma cena
  q->antes = c->tipo == FORA_ORDEM ? q->certo : tempo(&B, mestre(&A, pA - 1)) + .5;
  if (q->certo - q->antes < 2) q->antes = q->certo;
  // teto: o ponto esta numa cena que a nova TROCOU por outra; ali qualquer
  // instante da substituta serve (nada do filme comum e pulado)
  q->teto = q->certo;
  if (c->tipo != FORA_ORDEM && falta(&B, m)) { double x = m; while (x < durM && (falta(&A, x) || falta(&B, x))) x += .1; q->teto = tempo(&B, x); }
  // piso da emenda: 20 s (e 1 de tolerancia) de filme que existe nas duas, contados para tras
  double w = m, soma = 0;
  while (w > 0 && soma < 21) { w -= .1; if (!falta(&A, w) && !falta(&B, w)) soma += .1; }
  q->piso = tempo(&B, w);
  q->a = documento(&ea, "pt", LEGENDA_DOC_COMPLETO | (c->est & 1 ? LEGENDA_DOC_FIM_ESTIMADO : 0));
  q->b = documento(&eb, c->idiomas ? "en" : "pt", LEGENDA_DOC_COMPLETO | (c->est & 2 ? LEGENDA_DOC_FIM_ESTIMADO : 0));
  assert(q->a && q->b);
  free(f.v); free(g.v); free(ea.v); free(eb.v);
}

// --- contratos -----------------------------------------------------------------------
static int cancelarJa(void *u) { return ++*(int *)u > 3; }
static void contratos(void) {
  Caso c = { .nome = "x", .off = 8 }; Par q; semente = 99; montar(&c, &q);
  PontoLegPedido p = { .antiga = q.a, .nova = q.b, .ponto = q.p, .durAntiga = q.dA, .durNova = q.dB, .orcamentoMs = 60000 };
  PontoLegResultado r = pontoleg_achar(&p), s = pontoleg_achar(&p);
  assert(r.aceito && fabs(r.ponto - q.certo) < .5 && fabs(r.ponto - r.destino - 2) < 1e-9 && r.trecho == 1 && !r.emenda);
  assert(s.aceito && s.ponto == r.ponto);   // mesma entrada, mesma resposta
  assert(pontoleg_achar(NULL).motivo == PONTOLEG_INVALIDO);
  PontoLegPedido x = p; x.ponto = NAN; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  x = p; x.ponto = q.dA + 5; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  x = p; x.durNova = 0; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  x = p; x.ponto = -1; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  x = p; x.durNova = INFINITY; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  x = p; x.orcamentoMs = -1; assert(pontoleg_achar(&x).motivo == PONTOLEG_INVALIDO);
  // pontas do filme: sem falas dos dois lados, recusa e nao le fora da linha
  x = p; x.ponto = 0; assert(!pontoleg_achar(&x).aceito);
  x = p; x.ponto = q.dA; assert(!pontoleg_achar(&x).aceito);
  x = p; x.nova = NULL; assert(pontoleg_achar(&x).motivo == PONTOLEG_SEM_LINHA);
  x = p; x.nova = q.a; assert(pontoleg_achar(&x).motivo == PONTOLEG_SEM_LINHA);
  // fonte nova curta demais para o ponto achado
  x = p; x.durNova = r.ponto - 1; assert(pontoleg_achar(&x).motivo == PONTOLEG_LONGE);
  int voltas = 0; x = p; x.cancelar = cancelarJa; x.usuario = &voltas;
  PontoLegResultado k = pontoleg_achar(&x); assert(!k.aceito && k.motivo == PONTOLEG_CANCELADO);
  // parcial, janela, forced e outra sessao: sem linha
  unsigned ruins[] = { 0, LEGENDA_DOC_COMPLETO | LEGENDA_DOC_JANELA, LEGENDA_DOC_COMPLETO | LEGENDA_DOC_FORCED, LEGENDA_DOC_COMPLETO | LEGENDA_DOC_SINAIS };
  int n; const LegendaCue *v = legenda_documento_dados(q.b, &n);
  for (int i = 0; i < 5; i++) {
    LegendaDocumentoInfo info = *legenda_documento_info(q.b);
    if (i < 4) info.flags = ruins[i]; else info.sessao++;
    LegendaDocumento *d = legenda_documento_de_cues(v, n, &info);
    x = p; x.nova = d; assert(pontoleg_achar(&x).motivo == PONTOLEG_SEM_LINHA);
    legenda_documento_liberar(d);
  }
  // duracaoSeg diferente na linha nova nao pode derrubar a conta
  LegendaDocumentoInfo info = *legenda_documento_info(q.b); info.duracaoSeg = q.dB;
  LegendaDocumento *d = legenda_documento_de_cues(v, n, &info);
  x = p; x.nova = d; assert(pontoleg_achar(&x).aceito);
  legenda_documento_liberar(d); legenda_documento_liberar(q.a); legenda_documento_liberar(q.b);
  assert(strcmp(pontoleg_motivo(PONTOLEG_MEMORIA), "out_of_memory") == 0 && strcmp(pontoleg_motivo((PontoLegMotivo)99), "invalid") == 0);
  puts("contratos: ok");
}
// A inversa e exata: legenda -> video -> legenda volta ao mesmo instante, em
// atraso, velocidade, trechos e ancoras; e nunca inventa video.
static void inversa(void) {
  int tipos[3] = { 0 }, ancoras = 0, buracos = 0; long pontos = 0; double pior = 0;
  assert(autosync_mapa_video(NULL, 12.5) == 12.5);
  for (int s = 0; s < 120; s++) {
    semente = 31337u * (unsigned)(s + 1);
    Evs f = { 0 }, eb = { 0 }; double dur = entre(5000, 7000); falar(&f, 40, dur, 1);
    Versao A = { .esc = 1 }, B = { .esc = s % 3 == 1 ? 25 / 23.976 : 1, .off = s % 3 ? 4 : 9 };
    if (s % 3 == 2) cortar(s % 2 ? &A : &B, dur * entre(.3, .7), entre(20, 90));
    Autor a = { .02, .04, .02, .02, 0, 0, 0 }; Evs ea = ler(&f, &A, &a, dur); eb = ler(&f, &B, &a, dur);
    if (s % 4 == 0) for (int i = 100; i < 140 && i < eb.n; i++) { eb.v[i].ini += .4; eb.v[i].fim += .4; }   // vizinhanca deslocada: ancoras
    LegendaDocumento *da = documento(&ea, "pt", 1), *db = documento(&eb, "pt", 1);
    AutoSyncConfig cfg = autosync_config(AUTOSYNC_QUICK); cfg.orcamentoMs = 20000; AutoSyncMapa *m = NULL;
    AutoSyncResultado r = autosync_alinhar(da, db, &cfg, NULL, NULL, &m);
    if (m) {
      tipos[r.tipo]++; ancoras += r.ancoras > 0;
      double ant = -1e30;
      for (double x = 0; x < dur; x += .37) {
        double t = autosync_mapa_video(m, x);
        if (t == AUTOSYNC_SEM_VIDEO) { buracos++; continue; }
        assert(t > ant - .11); ant = t;
        double volta = autosync_mapa_tempo(m, t);
        // na folga de 0,1 s de uma emenda colada o video fica com um dos lados
        if (volta == AUTOSYNC_SEM_LEGENDA) { buracos++; continue; }
        pior = fmax(pior, fabs(volta - x)); pontos++;
      }
    }
    autosync_mapa_liberar(m); legenda_documento_liberar(da); legenda_documento_liberar(db); free(f.v); free(ea.v); free(eb.v);
  }
  printf("inversa: %ld pontos, pior volta %.6f s; mapas atraso=%d velocidade=%d trechos=%d com ancora=%d; sem par=%d\n",
         pontos, pior, tipos[0], tipos[1], tipos[2], ancoras, buracos);
  assert(pontos > 100000 && tipos[1] > 10 && tipos[2] > 10 && ancoras > 5 && buracos > 0);
  assert(pior < .11);
}

typedef struct { int n, certo, emenda, recusou, errado, trecho[5], motivos[16]; double soma, pior, cpu, cpuMax, confErr; } Placar;
static double cpuAgora(void) { struct timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); return t.tv_sec * 1000.0 + t.tv_nsec / 1e6; }
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  int sementes = argc > 1 ? atoi(argv[1]) : 40, verboso = argc > 2;
  int desde = getenv("DESDE") ? atoi(getenv("DESDE")) : 0;
  contratos(); inversa();
  Placar tot = { 0 };
  printf("%-28s %6s %6s %6s %7s %6s %7s %7s %7s %7s  %s\n", "caso", "n", "certo", "emenda", "recusou", "ERRADO", "medio s", "pior s", "cpu ms", "max ms", "trecho 1/2/3/4");
  for (int c = 0; c < NCASOS; c++) {
    if (getenv("CASO") && !strstr(casos[c].nome, getenv("CASO"))) continue;
    Placar s = { 0 };
    for (int k = desde; k < desde + sementes; k++) {
      semente = 0x9E3779B97F4A7C15ULL * (unsigned long long)(c * 1000003ULL + (unsigned)k + 1);
      Par q; montar(&casos[c], &q);
      PontoLegPedido p = { .antiga = q.a, .nova = q.b, .ponto = q.p, .durAntiga = q.dA, .durNova = q.dB, .orcamentoMs = 60000 };
      double t0 = cpuAgora(); PontoLegResultado r = pontoleg_achar(&p); double ms = cpuAgora() - t0;
      s.n++; s.cpu += ms; s.cpuMax = fmax(s.cpuMax, ms);
      double e = r.ponto - q.certo;
      if (fabs(r.ponto - q.antes) < fabs(e)) e = r.ponto - q.antes; const char *fim;
      if (!r.aceito) { s.recusou++; s.motivos[r.motivo]++; fim = "recusou"; }
      else {
        s.trecho[r.trecho]++;
        if (casos[c].recusar) { s.errado++; fim = "ERRADO"; }
        else if (fabs(e) <= 1) { s.certo++; s.soma += fabs(e); s.pior = fmax(s.pior, fabs(e)); fim = "certo"; }
        else if (r.emenda && visto(&q, r.ponto)) { s.emenda++; fim = "emenda"; }
        else if (r.ponto >= (r.emenda ? q.piso : q.certo - 1) && r.ponto <= q.teto + 1) { s.emenda++; fim = "emenda"; }
        else { s.errado++; fim = "ERRADO"; }
      }
      if (verboso || !strcmp(fim, "ERRADO"))
        printf("  %s s=%d %s %s/%s tr=%d em=%d p=%.1f certo=%.1f piso=%.1f deu=%.1f conf=%.3f cob=%.3f falas=%d\n", casos[c].nome, k, fim, pontoleg_motivo(r.motivo),
               autosync_motivo(r.motor), r.trecho, r.emenda, q.p, q.certo, q.piso, r.ponto, r.confianca, r.cobertura, r.falas);
      legenda_documento_liberar(q.a); legenda_documento_liberar(q.b);
    }
    printf("%-28s %6d %6d %6d %7d %6d %7.3f %7.3f %7.1f %7.1f  %d/%d/%d/%d ", casos[c].nome, s.n, s.certo, s.emenda, s.recusou, s.errado,
           s.certo ? s.soma / s.certo : 0, s.pior, s.cpu / s.n, s.cpuMax, s.trecho[1], s.trecho[2], s.trecho[3], s.trecho[4]);
    for (int i = 0; i < 16; i++) if (s.motivos[i]) printf(" %s=%d", pontoleg_motivo((PontoLegMotivo)i), s.motivos[i]);
    puts("");
    tot.n += s.n; tot.certo += s.certo; tot.emenda += s.emenda; tot.recusou += s.recusou; tot.errado += s.errado;
    tot.soma += s.soma; tot.pior = fmax(tot.pior, s.pior); tot.cpu += s.cpu; tot.cpuMax = fmax(tot.cpuMax, s.cpuMax);
    fflush(stdout);
  }
  printf("TOTAL n=%d certo=%d emenda=%d recusou=%d errado=%d erro_medio=%.3fs erro_pior=%.3fs cpu_media=%.1fms cpu_max=%.1fms\n", tot.n, tot.certo,
         tot.emenda, tot.recusou, tot.errado, tot.certo ? tot.soma / tot.certo : 0, tot.pior, tot.n ? tot.cpu / tot.n : 0, tot.cpuMax);
  return tot.errado != 0;
}
