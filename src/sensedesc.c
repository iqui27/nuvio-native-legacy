// Ver sensedesc.h: so a regra pura; o resto esta em sensepag_descanso.inc.
#include "sensedesc.h"

static unsigned rnd(unsigned *e) { *e = *e * 1664525u + 1013904223u; return *e >> 8; }
void sensedesc_sortear(const int *tipo, int n, unsigned s, int *ord) {
  int usado[64] = { 0 }, ant = 0;
  if (n > 64) n = 64;
  for (int i = 0; i < n; i++) {
    // Sorteia o DESENHO, entre os que nao sao o anterior, e depois o titulo dele: assim os
    // raros aparecem tanto quanto os que tem muitos titulos.
    int tp[16], nt = 0, cand[64], nc = 0, alvo;
    for (int v = 0; v < 2 && !nt; v++) for (int j = 0; j < n; j++) { int ja = usado[j] || (!v && tipo[j] == ant); for (int q = 0; q < nt && !ja; q++) ja = tp[q] == tipo[j]; if (!ja && nt < 16) tp[nt++] = tipo[j]; }
    alvo = tp[rnd(&s) % (unsigned)nt];
    for (int j = 0; j < n; j++) if (!usado[j] && tipo[j] == alvo) cand[nc++] = j;
    ord[i] = cand[rnd(&s) % (unsigned)nc]; usado[ord[i]] = 1; ant = alvo;
  }
}
