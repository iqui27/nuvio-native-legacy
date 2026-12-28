// As pecas do inspetor em C (src/ajustes_pecas_dados.inc) contra as do prototipo:
// mesmos valores, mesma fase e mesmo foco devolvem as mesmas formas, na mesma ordem.
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/nv_tokens.h"
typedef struct { char k; float v[7]; const char *s; unsigned c; } TForma;
#include AMOSTRAS
static int jogo, foco, nF; static float pcFase; static TForma F[400]; static char bufs[256][512]; static int nb;
static char *novo(void) { return bufs[nb++ % 256]; }
static const char *i18n(const char *s) { return s; }
static float pcV(int op) { return TV[jogo][op]; }
static const char *pcX(int op) { return TX[jogo][op]; }
#include "../src/ajustes_pecas_base.inc"
static void poe(char k, float a, float b, float c, float d, float e, float o, float w, const char *s, unsigned cor) {
  if (k != 'z' && o <= 0.004f) return;
  if (k == 't' && !s[0]) return;
  F[nF++] = (TForma){ k, { a, b, c, d, e, o, w }, s, cor };
}
static unsigned pcCor(const char *n, unsigned s) { for (size_t i = 0; i < sizeof CORES / sizeof *CORES; i++) if (!strcmp(CORES[i].n, n)) return CORES[i].c; return s; }
static unsigned pcCorLeg(const char *n, unsigned s) { for (size_t i = 0; i < sizeof CORESLEG / sizeof *CORESLEG; i++) if (!strcmp(CORESLEG[i].n, n)) return CORESLEG[i].c; return s; }
static void pcRet(float x, float y, float w, float h, float r, unsigned c, float o) { poe('r', x, y, w, h, r, o, 0, "", c); }
static void pcBorda(float x, float y, float w, float h, float r, unsigned c, float e, float o) { poe('b', x, y, w, h, r, o, e, "", c); }
static void pcDisco(float x, float y, float r, unsigned c, float o) { poe('c', x, y, r, 0, 0, o, 0, "", c); }
static void pcLuz(float x, float y, float r, unsigned c, float o) { poe('l', x, y, r, 0, 0, o, 0, "", c); }
static void pcDegrade(float x, float y, float w, float h, float r, unsigned c) { poe('d', x, y, w, h, r, 1, 0, "", c); }
static void pcLogo(float x, float y, float z, int logo, float o) { poe('m', x, y, z, 0, 0, o, (float)logo, "", 0); }
static void pcAnel(float x, float y, float r, unsigned c, float e, float o) { poe('o', x, y, r, 0, 0, o, e, "", c); }
static void pcTraco(const char *d, unsigned c, float e, float o) { poe('p', 0, 0, 0, 0, 0, o, e, d, c); }
static void pcArea(const char *d, unsigned c, float o) { poe('f', 0, 0, 0, 0, 0, o, 0, d, c); }
static void pcArte(float x, float y, float w, float h, float r, int n, float o, int fit) { (void)fit; poe('i', x, y, w, h, r, o, (float)n, "", 0); }
static void pcIcone(const char *n, float x, float y, float z, unsigned c, float o) { poe('g', x, y, z, 0, 0, o, 0, n, c); }
static void pcTexto(float x, float y, float w, const char *s, float z, unsigned c, float o, int b, int al, const char *fonte) { (void)fonte; poe('t', x, y, w, z, (float)b, o, (float)al, s, c); }
static void pcZ(float x, float y, float w, float h, float r) { poe('z', x - 3, y - 3, w + 6, h + 6, r + 3, 1, 0, "", 0); }
#include "../src/ajustes_pecas_dados.inc"
// Texto igual; nos caminhos os numeros valem com folga.
static int texto(const char *a, const char *b) {
  while (*a && *b) {
    char *fa, *fb;
    double x = strtod(a, &fa), y = strtod(b, &fb);
    if (fa != a && fb != b) { if (fabs(x - y) > 0.06) return 0; a = fa; b = fb; }
    else if (*a++ != *b++) return 0;
  }
  return !*a && !*b;
}
int main(void) {
  int ruins = 0, n = (int)(sizeof CASOS / sizeof *CASOS), total = 0;
  for (int i = 0; i < n; i++) {
    int ok = 1, j;
    const char *nome = NOMES[CASOS[i].peca];
    jogo = CASOS[i].jogo; foco = CASOS[i].foco; pcFase = CASOS[i].fase; pcFocoOp = foco; nF = 0;
    for (j = 0; j < (int)(sizeof PECAS / sizeof *PECAS) && strcmp(PECAS[j].nome, nome); j++) ;
    PECAS[j].pintar();
    for (j = 0; ok && j < CASOS[i].n; j++) {
      const TForma *e = &FORMAS[CASOS[i].de + j], *a = &F[j];
      if (j >= nF || a->k != e->k || !texto(a->s, e->s) || (e->k != 'i' && e->k != 'z' && a->c != e->c)) ok = 0;
      for (int k = 0; ok && k < 7; k++) if ((e->k != 'z' || k < 5) && fabsf(a->v[k] - e->v[k]) > 0.02f) ok = 0;
      if (!ok && ruins < 12) printf("FALHA %s jogo %d foco %d forma %d: %c %.2f %.2f %.2f %.2f %.2f o %.3f %.2f '%s' %06x / protótipo %c %.2f %.2f %.2f %.2f %.2f o %.3f %.2f '%s' %06x\n", nome, jogo, foco, j,
        a->k, a->v[0], a->v[1], a->v[2], a->v[3], a->v[4], a->v[5], a->v[6], a->s, a->c, e->k, e->v[0], e->v[1], e->v[2], e->v[3], e->v[4], e->v[5], e->v[6], e->s, e->c);
    }
    if (ok && nF != CASOS[i].n) { ok = 0; if (ruins < 12) printf("FALHA %s: %d formas, protótipo %d\n", nome, nF, CASOS[i].n); }
    total += CASOS[i].n; ruins += !ok;
  }
  printf("%s: %d casos, %d formas, %d diferentes\n", ruins ? "FAIL" : "PASS", n, total, ruins);
  return ruins != 0;
}
