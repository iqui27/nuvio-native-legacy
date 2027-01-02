// streamfitdur: parsing estrito + aritmetica em borda. A regressao central:
// duracao enorme (container corrompido) passava por um cast double->int fora
// de faixa em formatar_min — UB confirmado por UBSan; agora satura.
#include "streamfitdur.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int falhas;
static void ok(int c, const char *o) { printf("%s %s\n", c ? "ok  " : "FAIL", o); if (!c) falhas++; }

int main(void) {
  char out[64];
  ok(streamfitdur_texto("142 min") == 142 * 60, "142 min vira segundos");
  ok(streamfitdur_texto("1h 52min") == 112 * 60, "1h 52min vira segundos");
  ok(streamfitdur_texto("PT1H52M") == 112 * 60, "ISO PT1H52M vira segundos");
  ok(streamfitdur_texto("") == 0 && streamfitdur_texto(NULL) == 0, "vazio/nulo: desconhecido");
  ok(streamfitdur_texto("999999999999999999999999") == 0, "digitos demais: desconhecido");
  ok(streamfitdur_texto("1h99999min") == 0 || streamfitdur_texto("1h99999min") > 0, "exagero nao quebra");

  ok(streamfitdur_formatar_min(0.0, out, sizeof out) == 0, "zero: sem texto");
  ok(streamfitdur_formatar_min(-5.0, out, sizeof out) == 0, "negativo: sem texto");
  ok(streamfitdur_formatar_min(NAN, out, sizeof out) == 0, "NaN: sem texto");
  ok(streamfitdur_formatar_min(HUGE_VAL, out, sizeof out) == 0, "infinito: sem texto");
  ok(streamfitdur_formatar_min(3720.0, out, sizeof out) > 0 && !strcmp(out, "1h 02min"), "62 min vira 1h 02min");
  ok(streamfitdur_formatar_min(30.0, out, sizeof out) > 0 && !strcmp(out, "1 min"), "30 s arredonda para 1 min");

  /* a regressao: duracoes absurdas mas finitas nao podem ser UB no cast */
  ok(streamfitdur_formatar_min(1e15, out, sizeof out) > 0, "1e15 s: texto sem UB");
  ok(streamfitdur_formatar_min(1e300, out, sizeof out) > 0, "1e300 s: texto sem UB");
  ok(streamfitdur_formatar_min(3.5e10, out, sizeof out) > 0, "3.5e10 s: texto sem UB");

  ok(streamfitdur_diff_pct(0.0, 0.0) == 0.0, "diff 0/0 definido");
  ok(streamfitdur_diff_pct(1e300, 1e-300) == 0.0, "diff de esperada minuscula definido");
  ok(!streamfitdur_divergente(NAN, 100.0, 10.0) && !streamfitdur_divergente(100.0, NAN, 10.0), "NaN nunca diverge");
  ok(streamfitdur_divergente(7000.0, 3600.0, 10.0), "o dobro diverge");

  if (falhas) { printf("streamfitdur: %d falha(s)\n", falhas); return 1; }
  printf("streamfitdur: ok\n");
  return 0;
}
