// trocaDeTituloSeSolicitada() REAL de src/app.c (o runner a injeta abaixo) com o
// Continuar/Rever da ficha da pessoa: toca so o titulo pedido, tambem quando ele
// vem pela rede, e o Voltar nao herda a intencao (PR 1413).
#include <SDL2/SDL.h>
#include <assert.h>
#include "catalogo.h"
#include "creditotoca.h"
static CatItem cat[2];
static CreditoToca pedido;
static int pedAbrir = -1, pronto = -1, buscando, aberta = -1, tocou, menu;
const CatItem *cat_item(int i) { return i >= 0 && i < 2 ? &cat[i] : NULL; }
static int detail_pediu_abrir(void) { int v = pedAbrir; pedAbrir = -1; return v; }
static int detail_credito_toca(const CatItem *c) { return creditotoca_tomar(&pedido, c ? c->imdb : NULL, c ? c->tmdb : 0, c ? c->tipo : NULL); }
static int podeAbrirPorIndice(const CatItem *c) { return c && c->poster[0]; }
static void detail_volta_notar(int i) { (void)i; }
static int abrirItemPorIndice(int i, const CatItem *c) { (void)c; aberta = i; tocou = 0; creditotoca_limpar(&pedido); return 1; }
static int detail_aberto(void) { return aberta >= 0; }
static void detail_pedir_reproduzir(void) { tocou = 1; }
static int desc_titulo_buscando(void) { return buscando; }
static int desc_titulo_pronto(void) { int v = pronto; pronto = -1; return v; }
static int ctxlista_tomar(int i) { (void)i; int v = menu; menu = 0; return v; }
static int vertudo_tomar_titulo_tmdb(int i) { (void)i; return 0; }
static int player_aberto(void) { return 0; }
static int player_retido(void) { return 0; }
static void player_encerrar(void) {}
static struct { long tmdb; const char *nome, *arte; } spotPessoaDepois;
static Uint32 spotPessoaDesde;
#define SPOT_PESSOA_PRAZO_MS 1
#define SDL_GetTicks() 0u
static void detail_mostrar_pessoa(long t, const char *n, const char *a) { (void)t; (void)n; (void)a; }
#include "troca.inc"
int main(void) {
  for (int i = 0; i < 2; i++) { snprintf(cat[i].imdb, sizeof cat[i].imdb, "tt%d", i + 1); strcpy(cat[i].tipo, "series"); strcpy(cat[i].poster, "p"); cat[i].tmdb = 101 + i; }
  aberta = 0;
  creditotoca_armar(&pedido, "", 102, "tv");
  buscando = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && pedido.vale);                 // ainda buscando: a intencao espera
  buscando = 0; pronto = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 1 && tocou);                       // B abre E toca
  pedAbrir = 0; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !tocou);                      // Voltar: A nao toca sozinho
  creditotoca_armar(&pedido, "tt2", 0, "tv"); pedAbrir = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 1 && tocou);                       // o que ja estava no catalogo
  creditotoca_armar(&pedido, "", 101, "tv"); trocaDeTituloSeSolicitada();
  assert(!pedido.vale);                               // a busca falhou
  creditotoca_armar(&pedido, "", 101, "tv"); pedAbrir = 1; trocaDeTituloSeSolicitada();
  pronto = 0; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !tocou);                      // outro titulo abriu antes
  creditotoca_armar(&pedido, "", 102, "tv"); menu = 1; pronto = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !pedido.vale);                // era o menu de uma lista
  puts("creditotoca (app): ok");
  return 0;
}
