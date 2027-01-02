// A tira de cartoes da pagina do titulo segue os TITULOS, nao as posicoes.
//
// TCL do dono, 28/12: 20 s depois de abrir o app, a pagina dos Vingadores
// mostrava logo, texto e botoes certos sobre a arte de outro titulo. O catalogo
// tinha sido republicado em outra ordem: a pagina se reancora pelo imdb
// (revalidarIdx), mas a tira guardava so os indices da fileira.
// Antes do conserto as verificacoes 1 a 4 falham.
//
// Inclui detail.c para armar o carrossel direto (sem a home em Dinamica).
#include "catalogo.h"
#include "descoberta.h"
#include "home.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/detail.c"

#define NT 6
static int falhas;

static CatItem fazItem(int i) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt99998%02d", i);
  snprintf(c.titulo, sizeof c.titulo, "Filme %d", i);
  snprintf(c.tipo, sizeof c.tipo, "movie");
  snprintf(c.backdrop, sizeof c.backdrop, "https://exemplo.invalid/fundo-%d.jpg", i);
  return c;
}
static void confere(int ok, const char *o_que) {
  printf("%s: %s\n", ok ? "ok" : "FALHA", o_que);
  if (!ok) falhas++;
}
// O cartao k desenha a arte do filme `i`?
static int arteDoFilme(int k, int i) {
  char quer[80];
  const char *a = carIdx[k] >= 0 ? arteDe(carIdx[k]) : NULL;
  snprintf(quer, sizeof quer, "https://exemplo.invalid/fundo-%d.jpg", i);
  if (!a || strcmp(a, quer)) { printf("  cartao %d: quer %s, tem %s\n", k, quer, a ? a : "(nada)"); return 0; }
  return 1;
}
static void quadro(void) { detail_atualizar(0.016f, SDL_GetTicks()); }

int main(void) {
  CatItem v[NT + 1];
  HomeItem hi;
  int i, certos;
  for (i = 0; i < NT; i++) v[i] = fazItem(i);
  cat_definir_tudo(v, NT, NULL, 0);
  memset(&hi, 0, sizeof hi);
  hi.indice = 2;
  detail_abrir(&hi);
  carro = 1; carN = NT; carPos = carAplicado = 2; cartao = 1.0f; carOff = 2.0f;
  for (i = 0; i < NT; i++) carIdx[i] = i;
#ifndef SEM_CONSERTO
  carGuardar();
#endif
  quadro();
  for (certos = 0, i = 0; i < NT; i++) certos += arteDoFilme(i, i);
  confere(certos == NT, "0: cada cartao abre com a sua arte");

  // A ordem inverte: a posicao 2 passa a ser do filme 3.
  for (i = 0; i < NT; i++) v[i] = fazItem(NT - 1 - i);
  cat_definir_tudo(v, NT, NULL, 0);
  quadro();
  confere(!strcmp(cat_item(idx)->imdb, "tt9999802"), "a pagina segue no filme 2");
  confere(arteDoFilme(2, 2), "1: o cartao aberto mantem a propria arte");
  for (certos = 0, i = 0; i < NT; i++) certos += arteDoFilme(i, i);
  confere(certos == NT, "2: os vizinhos tambem");

  // O filme 3 (vizinho da direita) sai do catalogo: a seta o pula.
  for (i = 0; i < 3; i++) v[i] = fazItem(i);
  v[3] = fazItem(4); v[4] = fazItem(5);
  cat_definir_tudo(v, 5, NULL, 0);
  quadro();
  confere(carIdx[3] < 0 && arteDoFilme(4, 4), "3: quem saiu nao mostra a arte de outro");
  carPasso(1);
  confere(carPos == 4, "4: a seta pula quem saiu");
  carPos = carAplicado;

  // E volta quando o catalogo o traz de novo.
  for (i = 0; i < NT; i++) v[i] = fazItem(i);
  cat_definir_tudo(v, NT, NULL, 0);
  quadro();
  confere(arteDoFilme(3, 3), "5: de volta ao catalogo, volta a tira");
  printf(falhas ? "FALHOU\n" : "FIM\n");
  fflush(stdout);
  _exit(falhas ? 1 : 0);
}
