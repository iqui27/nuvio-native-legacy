// trocaDeTituloSeSolicitada() REAL de src/app.c (o runner a injeta abaixo) com o
// Continuar/Rever da ficha da pessoa: toca so o titulo pedido, tambem quando ele
// vem pela rede, e o Voltar nao herda a intencao (PR 1413). A serie so toca com a
// lista final e o episodio certo; o filme toca na hora.
#include <SDL2/SDL.h>
#include <assert.h>
#include "catalogo.h"
#include "creditotoca.h"
#include "diario.h"
static CatItem cat[2];
static CreditoToca pedido;
static int pedAbrir = -1, pronto = -1, buscando, aberta = -1, tocou, menu;
static int epT, epE, epR = 2, finais, cortada, resid, buscandoEps, pediuTemp, usuario, pediuEps, player, escolhendo;
static unsigned ciclo;
const CatItem *cat_item(int i) { return i >= 0 && i < 2 ? &cat[i] : NULL; }
static int detail_pediu_abrir(void) { int v = pedAbrir; pedAbrir = -1; return v; }
static int detail_credito_toca(const CatItem *c) { return creditotoca_tomar(&pedido, c ? c->imdb : NULL, c ? c->tmdb : 0, c ? c->tipo : NULL); }
static int podeAbrirPorIndice(const CatItem *c) { return c && c->poster[0]; }
static void detail_volta_notar(int i) { (void)i; }
static int abrirItemPorIndice(int i, const CatItem *c) { (void)c; aberta = i; ciclo++; tocou = 0; creditotoca_limpar(&pedido); return 1; }
static int detail_aberto(void) { return aberta >= 0; }
static unsigned detail_ciclo(void) { return aberta >= 0 ? ciclo : 0; }
static int detail_indice(void) { return aberta; }
static int detail_credito_episodio(int *t, int *e) { if (aberta < 0) return -1; *t = epT; *e = epE; return epE > 0 ? epR : 0; }
int cat_episodios_finais(int i, const char *id) { return finais && i == aberta && !strcmp(cat[i].imdb, id); }
int cat_episodio_na_cortada(int i, const char *id, int t, int e) { assert(i == aberta && !strcmp(cat[i].imdb, id) && t == epT && e == epE); return cortada ? 1 + resid : 0; }
int desc_episodios_carregando(int i) { assert(i == aberta); return buscandoEps; }
static int detail_pedido_usuario_pendente(void) { return usuario; }
static void desc_episodios(int i, int t) { assert(i == aberta); pediuEps++; pediuTemp = t; }
static void farolPendCancelar(void) {}
static int cwEspera, cwTocarT, cwTocarE, cwRewatch;
static CatItem cwEsperaItem;
static void cwCancelar(void) {
  cwEspera = cwTocarT = cwTocarE = 0;
  cwRewatch = -1;
}
static Uint32 cwEsperaDesde, agora = 1000;
#define CW_ESPERA_MS 15000u
static void detail_pedir_reproduzir(void) { tocou = 1; }
static int desc_titulo_buscando(void) { return buscando; }
static int desc_titulo_pronto(void) { int v = pronto; pronto = -1; return v; }
static int ctxlista_tomar(int i) { (void)i; int v = menu; menu = 0; return v; }
static int vertudo_tomar_titulo_tmdb(int i) { (void)i; return 0; }
static int player_aberto(void) { return player; }
static int player_visivel(void) { return player && !escolhendo; }
static int player_retido(void) { return 0; }
static void player_encerrar(void) {}
static struct { long tmdb; const char *nome, *arte; } spotPessoaDepois;
static Uint32 spotPessoaDesde;
#define SPOT_PESSOA_PRAZO_MS 1
#define SDL_GetTicks() agora
static unsigned esmaecer_entrada_geracao(void) { return 0; }
static void detail_mostrar_pessoa(long t, const char *n, const char *a) { (void)t; (void)n; (void)a; }
#include "troca.inc"
static void pedirSerie(void) {   // Continuar na serie B, que veio pela rede
  aberta = 0; tocou = finais = usuario = player = epT = epE = cwEspera = 0;
  creditotoca_armar(&pedido, "", 102, "tv"); pronto = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 1 && !tocou && cwEspera == 3);
}
static void passo(void) { if (cwEspera == 3) creditoEsperar(); }
static void serie(void) {
  strcpy(cat[1].tipo, "series");
  pediuEps = 0; pedirSerie(); assert(pediuEps == 1);
  passo(); assert(!tocou);                            // sem lista nao toca (era T1E1)
  epT = 1; epE = 1; passo(); assert(!tocou);          // lista provisoria: ainda nao
  epT = 3; epE = 5; finais = 1; passo();
  assert(tocou && cwTocarT == 3 && cwTocarE == 5 && !cwEspera);
  pedirSerie(); finais = 1; passo(); assert(!tocou && cwEspera);   // sem episodio certo
  agora += CW_ESPERA_MS + 1; passo(); epT = 3; epE = 5; passo();
  assert(!tocou && !cwEspera && aberta == 1);         // prazo: fica so a pagina
  pedirSerie(); pedAbrir = 0; trocaDeTituloSeSolicitada();
  epT = 3; epE = 5; finais = 1; passo(); assert(aberta == 0 && !tocou && !cwEspera);   // outra pagina
  pedirSerie(); aberta = -1; passo(); assert(!tocou && !cwEspera);                     // Voltar
  pedirSerie(); epT = 3; epE = 5; finais = usuario = 1; passo(); assert(!tocou && !cwEspera);
  pedirSerie(); epT = 3; epE = 5; finais = player = 1; passo(); assert(!tocou && !cwEspera);
  pedirSerie(); epT = 3; epE = 5; finais = player = escolhendo = 1; passo();
  assert(tocou && cwTocarT == 3 && cwTocarE == 5);    // titulo da sala: o player segue atras da pagina
  escolhendo = 0;
  // Mais episodios que o teto: a lista nunca fica inteira (cat_episodios_finais = 0).
  pedirSerie(); epT = 3; epE = 5; resid = 1; passo(); assert(!tocou && cwEspera);      // ainda provisoria
  cortada = 1; epR = 1; passo(); assert(!tocou && cwEspera);                           // so o primeiro da lista: nao
  epR = 2; passo(); assert(tocou && cwTocarT == 3 && cwTocarE == 5 && !cwEspera);      // concluida, com o episodio
  pedirSerie(); epT = 40; epE = 7; resid = 0; buscandoEps = 1; pediuEps = 0; passo();
  assert(!tocou && !pediuEps);                        // a busca em voo republicaria a lista
  buscandoEps = 0; passo(); passo(); assert(!tocou && pediuEps == 1 && pediuTemp == 40);   // pede a temporada, uma vez
  resid = 1; passo(); assert(tocou && cwTocarT == 40 && cwTocarE == 7);
  cortada = resid = 0;
  strcpy(cat[1].tipo, "anime"); pedirSerie();          // tipo ainda por resolver: vale o do credito
  strcpy(cat[1].tipo, "series");
}
int main(void) {
  for (int i = 0; i < 2; i++) { snprintf(cat[i].imdb, sizeof cat[i].imdb, "tt%d", i + 1); strcpy(cat[i].tipo, "movie"); strcpy(cat[i].poster, "p"); cat[i].tmdb = 101 + i; }
  aberta = 0;
  creditotoca_armar(&pedido, "", 102, "movie");
  buscando = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && pedido.vale);                 // ainda buscando: a intencao espera
  buscando = 0; pronto = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 1 && tocou);                       // B abre E toca
  pedAbrir = 0; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !tocou);                      // Voltar: A nao toca sozinho
  creditotoca_armar(&pedido, "tt2", 0, "movie"); pedAbrir = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 1 && tocou);                       // o que ja estava no catalogo
  creditotoca_armar(&pedido, "", 101, "movie"); trocaDeTituloSeSolicitada();
  assert(!pedido.vale);                               // a busca falhou
  creditotoca_armar(&pedido, "", 101, "movie"); pedAbrir = 1; trocaDeTituloSeSolicitada();
  pronto = 0; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !tocou);                      // outro titulo abriu antes
  creditotoca_armar(&pedido, "", 102, "movie"); menu = 1; pronto = 1; trocaDeTituloSeSolicitada();
  assert(aberta == 0 && !pedido.vale);                // era o menu de uma lista
  serie();
  puts("creditotoca (app): ok");
  return 0;
}
