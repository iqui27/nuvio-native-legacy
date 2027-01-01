// O destino visto na verificacao chega uma vez a abertura da mesma URL.
#include "../src/destinoconferido.h"
#include <assert.h>
#include <stdio.h>

static int saiu(const char *url, const char *cab, uint64_t agora, const char *esperado) {
  char *fim = destinoTomar(url, cab, agora);
  int ok = esperado ? fim && !strcmp(fim, esperado) : !fim;
  free(fim);
  return ok;
}
int main(void) {
  char url[16], fim[16];
  destinoGuardar("a", "cdn-a", "X: 1", 1000);
  assert(saiu("b", "X: 1", 1000, NULL) && saiu("a", "X: 2", 1000, NULL) && saiu("a", NULL, 1000, NULL));
  assert(saiu("a", "X: 1", 1000, "cdn-a"));
  assert(saiu("a", "X: 1", 1000, NULL));            // uma vez so
  destinoGuardar("a", "a", "", 1000);                 // sem redirecionamento
  destinoGuardar("a", "", "", 1000); destinoGuardar(NULL, "x", "", 1000);
  assert(saiu("a", "", 1000, NULL));
  destinoGuardar("a", "cdn-a", NULL, 1000);
  destinoGuardar("a", "cdn-b", "", 2000);             // o mais novo vence
  assert(saiu("a", NULL, 2000, "cdn-b") && saiu("a", "", 2000, NULL));
  destinoGuardar("a", "cdn-a", "", 1000);
  assert(saiu("a", "", 1000 + DESTINO_VALE_MS, NULL));
  destinoGuardar("a", "cdn-a", "", 5000);
  assert(saiu("a", "", 4999, NULL));                  // relogio para tras
  for (int i = 0; i < 6; i++) {                       // memoria limitada: saem os mais velhos
    snprintf(url, sizeof url, "u%d", i); snprintf(fim, sizeof fim, "f%d", i);
    destinoGuardar(url, fim, "", 1000 + (uint64_t)i);
  }
  assert(saiu("u0", "", 1010, NULL) && saiu("u1", "", 1010, NULL));
  assert(saiu("u2", "", 1010, "f2") && saiu("u5", "", 1010, "f5"));
  // Uma consulta depois do prazo solta tambem os enderecos dos outros links.
  assert(saiu("outra", "", 1010 + DESTINO_VALE_MS, NULL));
  for (int i = 0; i < DESTINO_VAGAS; i++) assert(!destinoVagas[i].url && !destinoVagas[i].fim);
  // A fonte largada perde o destino, com quaisquer cabecalhos. As outras ficam.
  destinoGuardar("a", "cdn-a", "X: 1", 1000); destinoGuardar("a", "cdn-a", "", 1000); destinoGuardar("b", "cdn-b", "", 1000);
  destinoEsquecer(NULL); destinoEsquecer(""); destinoEsquecer("a");
  assert(!destinoTomar("a", "X: 1", 1001) && !destinoTomar("a", "", 1001));
  { char *fim = destinoTomar("b", "", 1001); assert(fim && !strcmp(fim, "cdn-b")); free(fim); }
  puts("destino_conferido: PASS");
  return 0;
}
