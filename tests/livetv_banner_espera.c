// O banner do zapping mostra o canal em que o app vai parar, tambem com um
// pedido na fila enquanto o canal no ar escolhe a fonte. Os trechos vem do
// proprio src/player.c e src/aovivo.c (livetv_banner_espera.sh); aqui so dubles.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "aovivo.h"
#define N 5
#define NV_MOLA_FOCO 0
typedef struct { char imdb[80], titulo[80], poster[80]; } CatItem;
static int aberto = 1, pedZap, pedUltimo, canal, limitado = -1, salto, alvoBanner;
static AoVivoZap zapEst;
static float bannerAV;
static Uint32 relogio = 10000;
static Uint32 ticks(void) { return relogio; }
#define SDL_GetTicks ticks
static float anim_mola(float v, float alvo, float dt, int m) { (void)v; (void)dt; (void)m; return alvo; }
static const char *player_id_canal(void) { static char s[80]; snprintf(s, sizeof s, "%d", canal); return s; }
static int xtream_canal_limitado(const char *id) { return atoi(id) == limitado; }
#include "zap.h"
static int guia_zap_ver(const char *id, int dir, CatItem *it) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%d", aovivo_ordem(N, atoi(id), dir));
  return 1;
}
static int guia_programa_agora(const char *id, time_t t, EpgProg *p) { (void)id; (void)t; (void)p; return 0; }
static int guia_info_canal(const char *id, int *num, int *tot, char *cat, size_t n) {
  (void)tot; (void)cat; (void)n; *num = atoi(id); return 1; }
void aovivo_banner_desenhar(const AoVivoBanner *b, float a) { (void)a; salto = b->salto; alvoBanner = b->numero; }
#include "pedidos.h"
#include "quadro.h"
// Um quadro; devolve o canal do banner, -1 sem banner.
static int quadro(Uint32 ms) {
  relogio += ms; passo(0.016f, relogio);
  salto = 0; alvoBanner = -1; desenhar(); return alvoBanner;
}
static void zerar(int c) {
  canal = c; pedZap = pedUltimo = 0; memset(&zapEst, 0, sizeof zapEst); bannerAV = 0.0f; relogio += 10000;
}
// O que app.c faz quando a fonte e decidida.
static int cai(void) { CatItem it; int d = player_pediu_zap();
  return d && guia_zap_ver(player_id_canal(), d, &it) ? atoi(it.imdb) : -1; }
int main(void) {
  // Um CH+ na fila continua no banner; o segundo soma, antes e depois do prazo.
  zerar(0); avZap(1); assert(quadro(0) == 1 && salto == 1 && pedZap == 1);
  assert(quadro(500) == 1);
  avZap(1); assert(quadro(16) == 2 && salto == 2);
  // A fonte e decidida no meio da sequencia: o app espera o prazo dela.
  assert(cai() == -1 && quadro(16) == 2);
  assert(quadro(AV_ZAP_MS) == 2 && cai() == 2);
  assert(quadro(16) == -1);
  // Pontas da lista, nos dois sentidos.
  zerar(N - 1); avZap(1); quadro(0); avZap(1); assert(quadro(16) == 1); quadro(AV_ZAP_MS); assert(cai() == 1);
  zerar(0); avZap(-1); quadro(0); avZap(-1); assert(quadro(16) == N - 2); quadro(AV_ZAP_MS); assert(cai() == N - 2);
  // CH+ e CH- que se cancelam atraves da fila: sem banner e sem troca.
  zerar(0); avZap(1); quadro(0); avZap(-1);
  assert(quadro(16) == -1 && cai() == -1); quadro(AV_ZAP_MS); assert(cai() == -1 && !pedZap && !zapEst.pend);
  // O ultimo pedido vence: "ultimo canal" apaga o zap, e o zap apaga o "ultimo canal".
  zerar(0); avZap(1); quadro(0); avZap(1); avPedirUltimo();
  assert(quadro(16) == -1 && cai() == -1 && player_pediu_ultimo());
  zerar(0); avPedirUltimo(); avZap(1); assert(quadro(0) == 1 && !player_pediu_ultimo() && cai() == 1);
  // Conta de uma conexao: o alvo conferido e o total (3), nao so o ultimo toque (1).
  zerar(0); limitado = 3; pedZap = 2; avZap(1); assert(!zapEst.sozinho);
  limitado = 1; zerar(0); pedZap = 2; avZap(1); assert(zapEst.sozinho);
  // E o canal no ar conta sozinho, mesmo com o alvo em outra conta.
  limitado = 0; zerar(0); avZap(1); assert(!zapEst.sozinho);
  // Player fechado: o pedido velho sai, nao fica para a proxima sessao.
  zerar(0); pedZap = 1; zapEst.pend = 1; aberto = 0; assert(player_pediu_zap() == 1 && !pedZap);
  puts("livetv_banner_espera: ok");
  return 0;
}
