// Equipe, parcerias e a outra foto do episodio: um pedido ao TMDB que ficou SEM
// RESPOSTA e refeito depois de 30 s para o mesmo titulo; o que respondeu, nao.
#include "equipe.h"
#include "parceria.h"
#include "cbartes.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static _Atomic Uint32 agora = 1000;
static atomic_int pedidos, noAr;   // noAr: ha rede
Uint32 SDL_GetTicks(void) { return agora; }
const char *desc_chave_tmdb_reserva(void) { return "k"; }
char *rede_baixar_bin(const char *u, long s, long *n) { (void)u; (void)s; *n = 0; return NULL; }
char *rede_baixar(const char *u, long s) {
  (void)s;
  char *r = NULL;
  if (noAr) r = strdup(strstr(u, "/images") ? "{\"stills\":[]}" :
    "{\"cast\":[{\"id\":7,\"name\":\"Par\"}],\"crew\":[{\"id\":9,\"name\":\"Ben\",\"department\":\"Directing\",\"job\":\"Director\"}]}");
  pedidos++;
  return r;
}
static void espera(int n) { for (int i = 0; i < 2000 && pedidos < n; i++) usleep(1000); usleep(30000); assert(pedidos == n); }
int main(void) {
  static CatItem t;
  static FmCredito c[2];
  char u[200];
  strcpy(t.imdb, "tt1"); strcpy(t.tipo, "movie"); t.tmdb = 5;
  c[0].tmdb = 11; c[1].tmdb = 12; c[0].votos = c[1].votos = 3;

  equipe_pedir(&t); espera(1);
  equipe_pedir(&t); espera(1);                       // logo depois: nao insiste
  noAr = 1; agora += 29000; equipe_pedir(&t); espera(1);
  agora += 1000; equipe_pedir(&t); espera(2); assert(equipe_n(EQ_DIRECAO) == 1);
  agora += 90000; equipe_pedir(&t); espera(2);       // respondeu: uma vez so

  noAr = 0; pedidos = 0;
  parceria_pedir(1, c, 2); espera(2);
  parceria_pedir(1, c, 2); espera(2);
  noAr = 1; agora += 30000; parceria_pedir(1, c, 2); espera(4); assert(parceria_n() == 1);
  agora += 90000; parceria_pedir(1, c, 2); espera(4);

  noAr = 0; pedidos = 0;
  cbartes_ep_pedir(&t, 1, 1, "x"); assert(cbartes_ep(&t, 1, 1, u, sizeof u) == 0 || pedidos);
  espera(1); assert(cbartes_ep(&t, 1, 1, u, sizeof u) == -1);
  cbartes_ep_pedir(&t, 1, 1, "x"); espera(1);
  noAr = 1; agora += 30000; cbartes_ep_pedir(&t, 1, 1, "x"); espera(2);
  agora += 90000; cbartes_ep_pedir(&t, 1, 1, "x"); espera(2);
  puts("tmdb_denovo: ok");
  return 0;
}
