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
// O canal guardado com o guia ainda sem lista.
#define NV_ADDON_URL_MAX 600
#define i18n(s) (s)
static int tela, ficha, esperaLista, comecou, liberado = 1;
static uint64_t sessao = 1, base = 1;          // base: primeira sessao do dono atual
static uint64_t perfilSessaoAplicada = 1;      // a sessao que o app ja abriu
static const char *avisoCurto = "";
static int guia_canal_espera_lista(const char *id, const char *n, const char *b, int comecar) {
  (void)id; (void)n; (void)b; comecou += comecar && esperaLista > 0; return esperaLista; }
static int detail_aberto(void) { return ficha; }
static uint64_t nv_perfil_sessao_ler(void) { return sessao; }
static int nv_perfil_sessao_atual(uint64_t s) { return s == sessao; }
static int nv_perfil_fonte_atual(uint64_t s) { return s >= base && s <= sessao; }
static void glem_aviso_curto(const char *t) { avisoCurto = t; }
static int appLiveTvPermitida(void) { return liberado; }
static int g5ui_check_channel(const CatItem *it) { return it->imdb[0] != 0; }
static void player_fechar_mini(void) { mini = 0; }
#define SDL_GetTicks() 5000u
#include "guardado.h"
#include "pedidos.h"
static void esperarGuardado(void) {
  canal = 10; tocou = -1; esperaLista = 1; comecou = 0; avisoCurto = ""; ultimo = 1;
  pedidos(0);
  assert(tocou == -1 && !ultimo && canalEspera.ativo && comecou == 1 && *avisoCurto);
  avisoCurto = "";
  canalEsperaPasso(canalEspera.desde - 5); assert(canalEspera.ativo);   // relogio do quadro anterior
}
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
  // Base trocada com o guia sem lista: toca quando ela chega, uma vez.
  esperarGuardado(); aguardandoFonte = 2; esperaLista = 0;
  canalEsperaPasso(canalEspera.desde + 100); assert(tocou == -1);
  aguardandoFonte = 0; canalEsperaPasso(canalEspera.desde + 100);
  assert(tocou == 7 && !canalEspera.ativo && !*avisoCurto);
  // Prazo vencido avisa e nao abre o endereco morto.
  esperarGuardado(); canalEsperaPasso(canalEspera.desde + CANAL_ESPERA_MS);
  assert(tocou == -1 && !canalEspera.ativo && *avisoCurto);
  // A lista chegou sem o canal, ou falhou: avisa e o canal no ar continua.
  esperarGuardado(); esperaLista = -1; canalEsperaPasso(canalEspera.desde + 100);
  assert(tocou == -1 && canal == 10 && !canalEspera.ativo && *avisoCurto);
  avisoCurto = ""; ultimo = 1; pedidos(0);
  assert(tocou == -1 && canal == 10 && !canalEspera.ativo && *avisoCurto);
  // Sair da tela, abrir ficha, trocar de canal ou de perfil cancela em silencio.
  // Perfil/conta (k == 3) e sair da conta (k == 4) trocam o dono.
  for (int k = 0; k < 5; k++) {
    esperarGuardado(); esperaLista = 0;
    if (k == 0) tela++;
    if (k == 1) ficha = 1;
    if (k == 2) canal = 11;
    if (k == 3) perfilSessaoAplicada = base = ++sessao;
    if (k == 4) { base = ++sessao; perfilSessaoAplicada = 0; }
    canalEsperaPasso(canalEspera.desde + 100);
    assert(tocou == -1 && !canalEspera.ativo && !*avisoCurto);
    ficha = 0;
    perfilSessaoAplicada = sessao;
  }
  // Token renovado, mesmo dono: o pedido segue. O app zera o guia ao abrir a
  // sessao nova; so ai a carga recomeca, uma vez, com o prazo inteiro.
  esperarGuardado();
  Uint32 t0 = canalEspera.desde;
  sessao++; canalEsperaPasso(t0 + 100);
  assert(canalEspera.ativo && comecou == 1 && tocou == -1);
  perfilSessaoAplicada = sessao;
  canalEsperaPasso(t0 + CANAL_ESPERA_MS - 100);
  assert(canalEspera.ativo && comecou == 2 && !*avisoCurto);
  canalEsperaPasso(t0 + CANAL_ESPERA_MS + 100);
  assert(canalEspera.ativo && comecou == 2 && !*avisoCurto);
  esperaLista = 0; canalEsperaPasso(t0 + CANAL_ESPERA_MS + 200);
  assert(tocou == 7 && !canalEspera.ativo && !*avisoCurto);
  // Renovado e depois outro dono: cancela. E o prazo novo tambem vence.
  esperarGuardado(); perfilSessaoAplicada = ++sessao; canalEsperaPasso(t0 + 100);
  base = ++sessao; esperaLista = 0; canalEsperaPasso(t0 + 200);
  assert(tocou == -1 && !canalEspera.ativo && !*avisoCurto);
  perfilSessaoAplicada = sessao;
  esperarGuardado(); perfilSessaoAplicada = ++sessao; canalEsperaPasso(t0 + 100);
  canalEsperaPasso(t0 + 100 + CANAL_ESPERA_MS);
  assert(tocou == -1 && !canalEspera.ativo && *avisoCurto);
  // Player fechado: pedido velho e descartado, nao guardado para a proxima sessao.
  aberto = 0; tocou = -1; zap = ultimo = 1; pedidos(0); assert(tocou == -1 && !zap && !ultimo);
  puts("livetv_pedido_espera: ok");
  return 0;
}
