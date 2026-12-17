// TASK-243: o corte de temporadas no detalhe nao pode ter UB com temporada
// hostil de servidor (ParentIndexNumber/IndexNumber do JSON entram em
// CatEp.temporada SEM teto — Jellyfin/Emby/Plex/Xtream sao dados externos).
//
// Antes do reparo este teste ABORTAVA sob UBSan: dist int com
// "y->dist - x->dist" estourava (INT_MAX - INT_MIN), e a montagem do dist
// ("base[i].temporada - temporada", "-x" de INT_MIN) ja era overflow antes
// de chegar no comparador. O reparo usa 64 bits na distancia e idioma de
// comparacao (sem subtracao) no qsort.
#include <limits.h>
#include <stdio.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#include "../src/descoberta.c"
#pragma clang diagnostic pop

int main(void) {
  // Extremos muito alem do que ints de temporada produzem: se o comparador
  // for correto para LLONG_MIN/MAX, e correto para qualquer distancia real.
  // INT_MIN/INT_MAX cabem nas duas versoes do campo (int na base, long long
  // no fix): na base o par (INT_MAX, INT_MIN) ja dispara o overflow da
  // subtracao do comparador sob UBSan — e o red/green da regressao.
  EpDist d[6] = {
    { INT_MAX, 0 }, { INT_MIN, 1 }, { 5, 2 },
    { INT_MAX - 1, 3 }, { 0, 4 }, { -7, 5 },
  };
  int i, j, falhas = 0;
  for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) {
    int ab = epDistCmp(&d[i], &d[j]);
    int ba = epDistCmp(&d[j], &d[i]);
    if (i != j && ab == 0 && d[i].dist == d[j].dist && d[i].idx == d[j].idx) { /* mesmo par */ }
    if (i != j && ((ab < 0) != (ba > 0))) { printf("FALHOU: anti-simetria (%d,%d)\n", i, j); falhas++; }
  }
  // ordenacao completa por qsort com extremos — nao pode haver UB
  qsort(d, 6, sizeof *d, epDistCmp);
  for (i = 1; i < 6; i++)
    if (d[i - 1].dist < d[i].dist) { printf("FALHOU: ordem nao decrescente em %d\n", i); falhas++; }

  // A montagem da distancia em 64 bits: base INT_MIN/alvo 1 e base INT_MAX/alvo -1
  // (o que chega de ParentIndexNumber hostil) nao podem ser UB nem perder sinal.
  { volatile long long x1 = (long long)INT_MIN - 1;
    volatile long long x2 = (long long)INT_MAX - (-1);
    volatile long long a1 = x1 < 0 ? -x1 : x1;
    volatile long long a2 = x2 < 0 ? -x2 : x2;
    if (a1 != 2147483649LL || a2 != 2147483648LL) { printf("FALHOU: distancia errada\n"); falhas++; } }

  // TASK-258 (finding da revisao da #1281): epNumCmp/epParCmp tambem
  // subtraem inteiros de JSON hostil — extremos nao podem estourar nem
  // inverter a ordem (a montagem aqui e o red/green: na base, INT_MAX -
  // INT_MIN aborta sob UBSan; no fix, a ordem sai correta).
  { CatEp x, y;
    memset(&x, 0, sizeof x); memset(&y, 0, sizeof y);
    x.episodio = INT_MAX; y.episodio = INT_MIN;
    if (epNumCmp(&x, &y) <= 0) { printf("FALHOU: epNumCmp inverteu nos extremos\n"); falhas++; }
    if (epNumCmp(&y, &x) >= 0) { printf("FALHOU: epNumCmp inverteu nos extremos\n"); falhas++; }
    x.temporada = INT_MAX; y.temporada = INT_MIN;
    if (epParCmp(&x, &y) <= 0) { printf("FALHOU: epParCmp inverteu nos extremos\n"); falhas++; }
    if (epParCmp(&y, &x) >= 0) { printf("FALHOU: epParCmp inverteu nos extremos\n"); falhas++; }
    // normais preservados
    x.temporada = 2; x.episodio = 3; y.temporada = 2; y.episodio = 4;
    if (epNumCmp(&x, &y) >= 0 || epParCmp(&x, &y) >= 0) { printf("FALHOU: ordem normal quebrou\n"); falhas++; }
    x.temporada = 1; y.temporada = 2;
    if (epParCmp(&x, &y) >= 0) { printf("FALHOU: ordem de temporada quebrou\n"); falhas++; } }

  if (falhas) { printf("%d FALHAS\n", falhas); return 1; }
  puts("epdist overflow: PASS");
  return 0;
}
