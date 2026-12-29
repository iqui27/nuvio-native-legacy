// A decisao real da ficha Android. O video e o relogio sao controlados.
#define SDL_MAIN_HANDLED
#include "../src/detail.c"
#include <assert.h>

static Uint32 ticks;
static unsigned geracaoVideo;
static int fundo, cheia, donoVideo, fechou, buffer, poucaRam, leituras, mobile, modal;
float nv_layout_w = 1920, nv_layout_h = 1080;
float gfx_escala_tela_txt(void) { return 1; }
Uint32 SDL_GetTicks(void) { return ticks; }
int layout_modo_mobile(void) { return mobile; }
int ajustes_pagina_estilo(void) { return PAGINA_ESTILO_ORBITA; }
int trailer_aberto(void) { return fundo; }
int trailer_cheia(void) { return cheia; }
int trailer_dono(void) { return donoVideo; }
unsigned trailer_geracao(void) { return geracaoVideo; }
void trailer_fechar(void) { assert(fundo); fechou++; fundo = 0; }
int player_precarregar_estado(unsigned token) { assert(token == 41 || token == 42); return buffer; }
int memlog_pouca_memoria(void) { leituras++; return poucaRam; }
int faroldetalhe_focado(void) { return 0; }
int ilha_relogio_focado(void) { return 0; }
int ctx_aberto(void) { return modal; }
int dethero_nota_aberta(void) { return 0; }
int rewatchui_confirmar_aberta(void) { return 0; }
int sinopse_aberta(void) { return 0; }
int sinopse_ficha_aberta(void) { return 0; }
int sinopse_comentario_aberto(void) { return 0; }
int sinopse_frase_aberta(void) { return 0; }
int musicaui_visivel(void) { return 0; }
int trocaarte_aberto(void) { return 0; }
float trocaarte_visivel(void) { return 0; }
int reacao_aberta(void) { return 0; }
int amtui_aberta(void) { return 0; }
int detmais_aberto(void) { return 0; }
int episodios_menu_aberto(void) { return 0; }

static void novaFicha(void) {
  memset(&trailerPreparo, 0, sizeof trailerPreparo);
  ciclo++;
  ticks = 100; t = 1; aberto = 1; nivel = botao = 0;
  fundo = cheia = fechou = poucaRam = leituras = mobile = modal = 0;
  okDesceEm = pedFontes = pedReproduzir = pedReproduzirExterno = sobMenu = 0;
  donoVideo = TRAILER_DONO_NENHUM;
  trailerTentado = trailerAutoQual = 0;
  trailerCartaoPend = -1;
  trailercinema_zerar(&trailerCinema);
}
static void previa(void) {
  geracaoVideo++;
  fundo = trailerTentado = 1;
  trailerAutoQual = TRF_YOUTUBE;
  trailerRegistrarAuto();
}
static void seta(int de, int para) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = para ? SDLK_RIGHT : SDLK_LEFT;
  botao = de;
  int estava = focoPrimario();
  botao = para;
  trailerNavegacao(&e, estava, ciclo);
}
static void voltar(void) { seta(1, 0); ticks += 500; }

// O runner injeta as duas funcoes reais de app.c. Nao ha worker, rede ou JNI.
typedef struct { int sessaoPerfil; } ContextoTeste;
static struct {
  int tem, idx, lembrada, catalogo, temporada, episodio, bufferTentou, falhou;
  unsigned lista, token, tokenDescartado;
  ContextoTeste contexto;
  FonteFalhaSessao *falha;
} preparo;
static CatItem obra;
static Stream fonteTeste;
static int liberada, manual, limitado, vale, perfil, videoOcupado, cancelou, criou, excluiu;
const CatItem *cat_item(int i) { assert(i == idx); return &obra; }
int cat_indice_por_imdb(const char *id) { return -1; }
int cat_acrescentar(const CatItem *ci) { return -1; }
static void idDoAlvo(const CatItem *ci, char *s, size_t n) { snprintf(s, n, "filme"); }
static int preparoVale(const char *alvo, int lembrada) { return vale && !preparo.falhou; }
static int preparoContextoAtual(const ContextoTeste *c) { return perfil; }
int perfis_sessao_atual(uint64_t p) { return perfil; }
int perfis_sessao_travar(uint64_t p) { return perfil; }
void perfis_sessao_destravar(void) {}
int ajustes_fonte_precarregar(void) { return liberada; }
int ajustes_fonte_manual(void) { return manual; }
int player_aberto(void) { return 0; }
int player_mini_ativo(void) { return 0; }
int player_retido(void) { return 0; }
int video_ativo(void) { return fundo || videoOcupado; }
int xtream_url_limitada(const char *url) { return limitado; }
const Stream *stream_item(int i) { assert(i == 2); return &fonteTeste; }
unsigned stream_lista_geracao(void) { return 1; }
int stream_automatico_excluir(int i) { excluiu++; return 1; }
void fontefalha_marcar_aberta(FonteFalhaSessao *s) { excluiu++; }
void player_precarregar_cancelar(unsigned token) { assert(token == preparo.token); cancelou++; }
unsigned player_precarregar_novo_token(void) { return 42; }
int player_precarregar_fonte(int i, int t, int e, int fonte, unsigned token) {
  assert(!video_ativo() && !fundo && i == idx && fonte == 2 && token == 42);
  criou++; buffer = 1; return 1;
}
#include "preparo-app.inc"

static void preparar(void) {
  novaFicha();
  memset(&preparo, 0, sizeof preparo);
  preparo.tem = preparo.lista = preparo.bufferTentou = 1;
  preparo.idx = 2; preparo.catalogo = idx; preparo.token = 41;
  strcpy(fonteTeste.url, "https://fixture.invalid/video.mp4");
  liberada = vale = perfil = buffer = 1;
  manual = limitado = videoOcupado = cancelou = criou = excluiu = 0;
  detail_trailer_preparo(41);
}
static void integrar(void) {
  preparar();
  preparoObservarBuffer(); assert(!cancelou && preparo.token);
  assert(!trailerPreservarPreparo(ticks));
  buffer = 0; previa();
  preparoObservarBuffer(); preparoObservarBuffer();
  assert(cancelou == 1 && !preparo.token && !excluiu && !preparo.falhou);
  preparoBufferTentar(); assert(!fechou && !criou);
  voltar();
  liberada = 0; preparoBufferTentar(); liberada = 1;
  manual = 1; preparoBufferTentar(); manual = 0;
  limitado = 1; preparoBufferTentar(); limitado = 0;
  vale = 0; preparoBufferTentar(); vale = 1;
  perfil = 0; preparoBufferTentar(); perfil = 1;
  assert(!fechou && !criou);
  videoOcupado = 1; preparoBufferTentar();
  assert(fechou == 1 && !criou);
  videoOcupado = 0; preparoBufferTentar(); preparoBufferTentar();
  assert(fechou == 1 && criou == 1 && preparo.token == 42 && !preparo.tokenDescartado);
  buffer = 0; preparoObservarBuffer(); preparoBufferTentar();
  assert(cancelou == 2 && criou == 1 && !excluiu); // sem segunda reposicao

  preparar(); buffer = 0; preparoObservarBuffer(); preparoBufferTentar();
  assert(cancelou == 1 && !excluiu && !criou); // rede ou prazo, sem trailer
  preparar(); buffer = -1; preparoObservarBuffer();
  assert(cancelou == 1 && excluiu == 1 && preparo.falhou); // falha real segue a fila
  preparar(); preparo.token = preparo.bufferTentou = 0; detail_trailer_preparo(0);
  previa(); voltar(); preparoBufferTentar();
  assert(criou == 1 && fechou == 1 && !cancelou); // sonda terminou com a previa aberta
}

int main(void) {
  novaFicha(); previa();
  ticks += 10000;
  assert(!detail_trailer_ceder_preparo(0)); // foco de entrada
  seta(0, 0); ticks += 1000;
  assert(!detail_trailer_ceder_preparo(0)); // seta consumida, sem mudar o foco
  seta(1, 0); ticks += 499;
  assert(!detail_trailer_ceder_preparo(0));
  seta(0, 1); ticks += 600;
  assert(!detail_trailer_ceder_preparo(0));
  voltar();
  SDL_Event perdeu = { .type = SDL_APP_WILLENTERBACKGROUND };
  trailerNavegacao(&perdeu, 1, ciclo);
  assert(!detail_trailer_ceder_preparo(0));
  ticks = UINT32_MAX - 50; voltar();
  assert(detail_trailer_ceder_preparo(0));
  assert(fechou == 1 && trailerTentado && !trailerAutoQual && !trailerPreparo.geracao);
  assert(!detail_trailer_ceder_preparo(0) && fechou == 1);

  novaFicha(); previa(); voltar();
  cheia = 1; assert(!detail_trailer_ceder_preparo(0)); cheia = 0;
  trailerCartaoPend = 1; assert(!detail_trailer_ceder_preparo(0)); trailerCartaoPend = -1;
  donoVideo = TRAILER_DONO_HOME; assert(!detail_trailer_ceder_preparo(0)); donoVideo = 0;
  modal = 1; assert(!detail_trailer_ceder_preparo(0)); modal = 0;
  sobMenu = 1; assert(!detail_trailer_ceder_preparo(0)); sobMenu = 0;
  mobile = 1; assert(!detail_trailer_ceder_preparo(0)); mobile = 0;
  okDesceEm = 1; assert(!detail_trailer_ceder_preparo(0)); okDesceEm = 0;
  pedFontes = 1; assert(!detail_trailer_ceder_preparo(0)); pedFontes = 0;
  trailerCinema.oculta = 1; assert(!detail_trailer_ceder_preparo(0)); trailerCinema.oculta = 0;
  geracaoVideo++; // outro video, ainda que em segundo plano
  assert(!detail_trailer_ceder_preparo(0) && !fechou && !leituras);

  novaFicha(); previa();
  pedReproduzir = pedReproduzirExterno = 1;
  assert(!detail_trailer_ceder_preparo(0));
  pedReproduzirExterno = 0;
  assert(detail_trailer_ceder_preparo(0));

  novaFicha(); previa(); voltar(); poucaRam = 1;
  assert(!detail_trailer_ceder_preparo(0));
  assert(!detail_trailer_ceder_preparo(0) && leituras == 1 && !fechou);

  novaFicha(); detail_trailer_preparo(41); buffer = 2; voltar();
  assert(trailerPreservarPreparo(ticks) && trailerTentado);
  novaFicha(); detail_trailer_preparo(41); buffer = 1;
  assert(!trailerPreservarPreparo(ticks)); // foco inicial ainda deixa a previa entrar
  buffer = 0; previa(); voltar();          // a propria abertura descartou o token
  assert(!detail_trailer_ceder_preparo(42));
  assert(detail_trailer_ceder_preparo(41));
  assert(!detail_trailer_ceder_preparo(41) && fechou == 1);
  novaFicha(); detail_trailer_preparo(41); buffer = 1;
  assert(!trailerPreservarPreparo(ticks));
  previa(); voltar(); buffer = 0; // cancelamento posterior, alheio ao trailer
  assert(!detail_trailer_ceder_preparo(41) && !fechou);
  novaFicha(); detail_trailer_preparo(41); buffer = -1;
  assert(!trailerPreservarPreparo(ticks));
  previa(); voltar(); buffer = 0;
  assert(!detail_trailer_ceder_preparo(41) && !fechou);
  integrar();
  puts("trailer-preparo: ok");
}
