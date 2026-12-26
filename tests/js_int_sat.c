// TASK-258: o cast de js_num para int nao pode ser UB com numero hostil de
// JSON de servidor/addon externo — "(int)js_num(...)" com 1e300/-1e300 e
// float-cast-overflow reproduzido sob UBSan, e a classe tinha 255 sites em 43
// arquivos fora do T3.
//
// Antes do reparo este teste ABORTAVA sob UBSan na primeira chamada hostil.
// O reparo e o js_int com saturacao: toda faixa real (temporada/episodio/
// ordem/runtime sao pequenos) sai identica, e o hostil vira INT_MAX/INT_MIN
// definidos em vez de UB.
#include <limits.h>
#include <stdio.h>
#include "../src/js.h"

int main(void) {
  int falhas = 0;
  const char *hostil = "{\"season\": 1e300, \"episode\": -1e300, \"big\": 999999999999, \"neg\": -999999999999}";
  const char *normal = "{\"season\": 2, \"episode\": 7, \"runtime\": 45, \"zero\": 0}";

  // hostil: satura sem UB (red na base: aborto UBSan no cast)
  if (js_int(hostil, NULL, "season", -1) != INT_MAX) { printf("season hostil nao saturou em INT_MAX\n"); falhas++; }
  if (js_int(hostil, NULL, "episode", -1) != INT_MIN) { printf("episode hostil nao saturou em INT_MIN\n"); falhas++; }
  // grande mas dentro do double preciso: satura tambem (999999999999 > INT_MAX)
  if (js_int(hostil, NULL, "big", -1) != INT_MAX) { printf("big nao saturou\n"); falhas++; }
  if (js_int(hostil, NULL, "neg", -1) != INT_MIN) { printf("neg nao saturou\n"); falhas++; }

  // faixa real preservada bit a bit
  if (js_int(normal, NULL, "season", -1) != 2) { printf("season normal errada\n"); falhas++; }
  if (js_int(normal, NULL, "episode", -1) != 7) { printf("episode normal errado\n"); falhas++; }
  if (js_int(normal, NULL, "runtime", -1) != 45) { printf("runtime normal errado\n"); falhas++; }
  if (js_int(normal, NULL, "zero", -1) != 0) { printf("zero errado\n"); falhas++; }
  // padrao quando a chave falta e quando e hostil de ausencia
  if (js_int(normal, NULL, "inexistente", -1) != -1) { printf("padrao errado\n"); falhas++; }
  // limites exatos de int passam sem saturar
  { const char *lim = "{\"maxi\": 2147483647, \"mini\": -2147483648}";
    if (js_int(lim, NULL, "maxi", 0) != INT_MAX) { printf("INT_MAX exato errado\n"); falhas++; }
    if (js_int(lim, NULL, "mini", 0) != INT_MIN) { printf("INT_MIN exato errado\n"); falhas++; } }
  // fracao trunca como o cast original fazia
  { const char *frac = "{\"x\": 7.9, \"y\": -7.9}";
    if (js_int(frac, NULL, "x", 0) != 7) { printf("truncamento positivo errado\n"); falhas++; }
    if (js_int(frac, NULL, "y", 0) != -7) { printf("truncamento negativo errado\n"); falhas++; } }
  printf(falhas ? "js_int_sat: FALHOU (%d)\n" : "js_int_sat: PASS\n", falhas);
  return falhas;
}
