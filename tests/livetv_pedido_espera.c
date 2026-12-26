// CH+/CH- e "ultimo canal" pedidos enquanto o canal atual ainda escolhe a fonte
// (aguardandoFonte == 2) nao se perdem. O bloco vem do proprio src/app.c
// (livetv_pedido_espera.sh); aqui so ha dubles.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { char imdb[80]; } CatItem;
typedef struct { int n; } MnFonte;
enum { MN_ZAP_NADA, MN_ZAP_MINHA };
static int aguardandoFonte, zap, ultimo, aberto = 1, canal = 10, tocou = -1;
static char ultCanalId[80] = "7", ultCanalNome[140], ultCanalBase[600], idAtual[80];
static int player_pediu_zap(void) { int v = zap; zap = 0; return v; }
static int player_pediu_ultimo(void) { int v = ultimo; ultimo = 0; return v; }
static int player_aberto(void) { return aberto; }
static const char *player_id_canal(void) { snprintf(idAtual, sizeof idAtual, "%d", canal); return idAtual; }
static int guia_zap_da_volta(const char *id, int dir) { (void)id; (void)dir; return 0; }
static int mnMontar(MnFonte *f) { (void)f; return 0; }
static int mn_zap(int a, int b, int c) { (void)a; (void)b; (void)c; return MN_ZAP_NADA; }
static int tocarMinhaNoite(const char *id) { (void)id; return 0; }
static int guia_zap(const char *id, int dir, CatItem *it) { snprintf(it->imdb, sizeof it->imdb, "%d", atoi(id) + dir); return 1; }
static int guia_item_do_canal(const char *id, const char *n, const char *b, CatItem *it) {
  (void)n; (void)b; snprintf(it->imdb, sizeof it->imdb, "%s", id); return 1; }
static int guia_canal_anterior(const char *id, CatItem *it) { (void)id; (void)it; return 0; }
static void zapMarcar(const char *de, const char *para) { (void)de; (void)para; }
static int mini, pronto = 1, carregando, notado = -1;
static int player_mini_ativo(void) { return mini; }
static int video_pronto(void) { return pronto; }
static int player_carregando(void) { return carregando; }
static void guia_notar_no_ar(const char *id) { notado = atoi(id); }
static void guia_carregar(void) {}
static void mnAtualizar(Uint32 agora) { (void)agora; }
static void tocarCanal(const CatItem *it) { canal = tocou = atoi(it->imdb); }
#include "pedidos.h"
int main(void) {
  // CH+ na hora: 10 -> 11, que fica escolhendo a variante.
  zap = 1; pedidos(0); assert(canal == 11);
  aguardandoFonte = 2; tocou = -1;
  zap = 1; pedidos(0); assert(tocou == -1 && zap == 1);     // o segundo CH+ espera
  aguardandoFonte = 0; pedidos(0); assert(canal == 12 && !zap);
  tocou = -1; pedidos(0); assert(tocou == -1);              // e vale uma vez
  aguardandoFonte = 2; ultimo = 1; pedidos(0); assert(tocou == -1 && ultimo);
  aguardandoFonte = 0; pedidos(0); assert(canal == 7 && !ultimo);
  // O canal do CH+ entra no "ultimo canal" guardado quando tem imagem em tela cheia.
  notado = -1; pronto = 0; zap = 1; pedidos(0); assert(canal == 8 && notado == -1);
  pronto = carregando = 1; pedidos(0); assert(notado == -1);
  carregando = 0; mini = 1; pedidos(0); assert(notado == -1);   // previa do guia nao conta
  mini = 0; pedidos(0); assert(notado == 8);
  // Player fechado: pedido velho e descartado, nao guardado para a proxima sessao.
  aberto = 0; tocou = -1; zap = ultimo = 1; pedidos(0); assert(tocou == -1 && !zap && !ultimo);
  puts("livetv_pedido_espera: ok");
  return 0;
}
