#define _DEFAULT_SOURCE
#include "catalogo.h"
#include "player.h"
#include "ajustes.h"
#include "dados.h"
#include "central.h"
#include "plrilha.h"
#include "relogiocap.h"
#include "cenas.h"
#include "estatvivoui.h"
#include "perfis.h"
#include "ponteiro.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "video.h"
#include "idioma.h"
#include "seekr.h"
#include "intro.h"
#include "parental.h"
#include "artehero.h"
#include "descoberta.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Uint32 mockNow = 100000u;
static int mockPonteiro = 0;
static float mockX;
static int mockToque;
static int mockRecorte = 1;
// O simulador de desktop não confirma video_pausar. Neste percurso a
// próxima leitura do vídeo precisa refletir a ordem que o player enviou.
static int simularPausa, pausaRecebida;
static void fxPausar(int pausar) {
  if (simularPausa) pausaRecebida = pausar;
  else video_pausar(pausar);
}
static int fxTocando(void) {
  return simularPausa && pausaRecebida ? 0 : video_tocando();
}

typedef struct {
  float x, y, w, h;
  PonteiroFn focar, ativar;
  int a, b;
} SpyAlvo;

static SpyAlvo spyAlvos[256];
static int spyN = 0;
static int spyCamadaCount = 0;

static void spyPonteiroCamada(void) {
  spyCamadaCount++;
  spyN = 0;
  ponteiro_camada();
}

static void spyPonteiroAlvo(float x, float y, float w, float h,
                            PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (spyN < (int)(sizeof spyAlvos / sizeof spyAlvos[0])) {
    spyAlvos[spyN++] = (SpyAlvo){ x, y, w, h, focar, ativar, a, b };
  }
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}

static void spyPonteiroAlvoFaixa(float x, float y, float w, float h, float y0, float y1,
                                 PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  float cx = x, cy = y, cw = w, ch = h;
  if (cy < y0) { ch -= y0 - cy; cy = y0; }
  if (cy + ch > y1) ch = y1 - cy;
  if (ch > 0.0f && spyN < (int)(sizeof spyAlvos / sizeof spyAlvos[0])) {
    spyAlvos[spyN++] = (SpyAlvo){ cx, cy, cw, ch, focar, ativar, a, b };
  }
  ponteiro_alvo_faixa(x, y, w, h, y0, y1, focar, ativar, a, b);
}

static int spyCapReq[16], spyCapReqN = 0;
static GLuint spyCapAvail[MKV_MAX_CAPS];
static int spyCapQuadros(const int *idx, int n, GLuint *texs) {
  spyCapReqN = n < 16 ? n : 16;
  for (int i = 0; i < n; i++) {
    int k = idx[i];
    if (i < 16) spyCapReq[i] = k;
    texs[i] = (k >= 0 && k < MKV_MAX_CAPS) ? spyCapAvail[k] : 0;
  }
  return 1;
}

static void fxIntroPedirIds(const char *imdb, long tmdb, int t, int e, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)da; (void)dp;
}
static void fxIntroPedirIdsMap(const char *imdb, long tmdb, int t, int e, int it, int ie, double da, double dp) {
  (void)imdb; (void)tmdb; (void)t; (void)e; (void)it; (void)ie; (void)da; (void)dp;
}
static int marcadorVigente;
static int fxIntroAtivo(double pos, double *ini, double *fim, int *tipo, int *arquivo,
                        int *fimArquivo, double *fimMarcador, IntroAlvoAni *alvo) {
  if (!marcadorVigente)
    return intro_ativo_contrib(pos, ini, fim, tipo, arquivo, fimArquivo, fimMarcador, alvo);
  *alvo = (IntroAlvoAni){.inicio = 1100, .fim = 1150, .skipId = "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"};
  return 1;
}
static void fxParentalPedir(const char *imdb) { (void)imdb; }
static void fxDescEpisodios(int idxItem, int temporada) {
  (void)idxItem; (void)temporada;
}
static void fxDescEpisodiosGarantir(int idxItem) { (void)idxItem; }
static void fxSeekrPedir(const char *imdb, int t, int e, long durMs) {
  (void)imdb; (void)t; (void)e; (void)durMs;
}
static void fxSeekrPedirFonte(const SeekrFonte *f) { (void)f; }
static void fxSeekprobeIniciar(const char *u, const char *h) { (void)u; (void)h; }
static void fxArteheroLogoIni(const CatItem *item) { (void)item; }
static const char *fxArteheroLogo(const CatItem *item) { (void)item; return NULL; }
static const char *fxArteheroDestaque(const CatItem *item, int fonte, int dif) {
  (void)item; (void)fonte; (void)dif; return NULL;
}

#define SDL_GetTicks() mockNow
#define ponteiro_camada spyPonteiroCamada
#define ponteiro_alvo spyPonteiroAlvo
#define ponteiro_alvo_faixa spyPonteiroAlvoFaixa
#define ponteiro_ativo() mockPonteiro
#define ponteiro_x() mockX
#define ponteiro_toque() mockToque
#define video_recorte_fonte() mockRecorte
#define video_pausar fxPausar
#define video_tocando fxTocando
#define seekr_capitulo_quadros spyCapQuadros
#define intro_pedir_ids fxIntroPedirIds
#define intro_ativo_contrib fxIntroAtivo
#define intro_pedir_ids_mapeados fxIntroPedirIdsMap
#define parental_pedir fxParentalPedir
#define desc_episodios fxDescEpisodios
#define desc_episodios_garantir fxDescEpisodiosGarantir
#define seekr_pedir fxSeekrPedir
#define seekr_pedir_fonte fxSeekrPedirFonte
#define seekprobe_iniciar fxSeekprobeIniciar
#define artehero_logo_sessao_iniciar fxArteheroLogoIni
#define artehero_logo_sessao fxArteheroLogo
#define artehero_url_destaque fxArteheroDestaque
#include "../src/player.c"
#undef SDL_GetTicks
#undef ponteiro_camada
#undef ponteiro_alvo
#undef ponteiro_alvo_faixa
#undef ponteiro_ativo
#undef ponteiro_x
#undef ponteiro_toque
#undef video_recorte_fonte
#undef video_pausar
#undef video_tocando
#undef seekr_capitulo_quadros
#undef intro_pedir_ids
#undef intro_ativo_contrib
#undef intro_pedir_ids_mapeados
#undef parental_pedir
#undef desc_episodios
#undef desc_episodios_garantir
#undef seekr_pedir
#undef seekr_pedir_fonte
#undef seekprobe_iniciar
#undef artehero_logo_sessao_iniciar
#undef artehero_logo_sessao
#undef artehero_url_destaque

static GLuint fbo = 0, fboTex = 0;
static void renderFrame(float dt);

static void stepFrames(int n, float dt) {
  Uint32 stepMs = (Uint32)lroundf(dt * 1000.0f);
  for (int i = 0; i < n; i++) {
    mockNow += stepMs;
    SDL_PumpEvents();
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(4);
    player_atualizar(dt, mockNow);
    central_atualizar(dt, mockNow);
  }
}

static void renderFrame(float dt) {
  stepFrames(1, dt);
  spyN = 0;
  spyCamadaCount = 0;
  ponteiro_quadro(1);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, NV_TELA_W, NV_TELA_H);
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  player_desenhar(mockNow);
  central_desenhar(mockNow);
  plrilha_desenhar(mockNow);
}

static void sendKey(SDL_Keycode sym, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)repeat;
  if (central_aberta()) central_evento(&e);
  else player_evento(&e);
  if (!repeat) {
    SDL_Event up;
    memset(&up, 0, sizeof up);
    up.type = SDL_KEYUP;
    up.key.keysym.sym = sym;
    if (central_aberta()) central_evento(&up);
    else player_evento(&up);
  }
}

static void writeFile(const char *dir, const char *name, const char *txt) {
  char p[1024];
  FILE *f;
  snprintf(p, sizeof p, "%s/%s", dir, name);
  f = fopen(p, "w");
  assert(f != NULL);
  fputs(txt, f);
  fclose(f);
}

static void setupSeries(CatItem *out, int isSeries) {
  memset(out, 0, sizeof *out);
  snprintf(out->imdb, sizeof out->imdb, "tt11280740");
  snprintf(out->tipo, sizeof out->tipo, "%s", isSeries ? "series" : "movie");
  snprintf(out->titulo, sizeof out->titulo, "%s", isSeries ? "Severance" : "Project Hail Mary");
  snprintf(out->meta, sizeof out->meta, "2022 · Drama · Ficção · 16");
  if (isSeries) {
    out->temporada = 1;
    out->episodio = 4;
    snprintf(out->nomeEpisodio, sizeof out->nomeEpisodio, "O Você Que Você É");
  }
  cat_definir(out, 1);
  if (isSeries) {
    CatEp eps[5] = {0};
    for (int i = 0; i < 5; i++) {
      eps[i].temporada = 1;
      eps[i].episodio = i + 1;
      snprintf(eps[i].duracao, sizeof eps[i].duracao, "57 min");
      snprintf(eps[i].nome, sizeof eps[i].nome, "Episódio %d", i + 1);
    }
    snprintf(eps[3].nome, sizeof eps[3].nome, "O Você Que Você É");
    snprintf(eps[4].nome, sizeof eps[4].nome, "A Sinistra Barbárie da Óptica e Design");
    cat_definir_episodios(0, eps, 5);
  }
  player_abrir(0, NULL);
  if (isSeries) {
    player_definir_episodio(1, 4);
    player_shot_ep(1, 4, "O Você Que Você É", out->meta);
  } else {
    epT = epE = -1;
    linhaEp[0] = 0;
  }
  player_erro_fonte();
  player_limpar_erro_fonte();
  {
    VideoSimulacao v;
    memset(&v, 0, sizeof v);
    v.largura = 3840;
    v.altura = 1606;
    v.dv = 1;
    v.atmos = 1;
    v.aceita = 1;
    v.pronto = 1;
    v.tocando = 1;
    v.buscaMove = 1;
    v.duracao = 3430.0;
    v.pos = 1122.0;
    video_simular(&v);
  }
  player_shot_tocou("fixture://severance-s01e04.mp4", 1122.0, 3430.0);
  player_shot_video(1);
  intro_shot_definir(NULL, 0);
  parental_shot(NULL, NULL, 0);
  renderFrame(1.0f / 60.0f);
  renderFrame(1.0f / 60.0f);
}

static int findSpyBtn(int id, SpyAlvo *out) {
  for (int i = 0; i < spyN; i++) {
    if (spyAlvos[i].focar == ponteiroBotao && spyAlvos[i].a == id) {
      if (out) *out = spyAlvos[i];
      return 1;
    }
  }
  return 0;
}

static int findSpyBar(SpyAlvo *out) {
  for (int i = 0; i < spyN; i++) {
    if (spyAlvos[i].focar == ponteiroBarra) {
      if (out) *out = spyAlvos[i];
      return 1;
    }
  }
  return 0;
}

static int proporcaoSalva(void) {
  int modo = -1;
  FILE *f = fopen(prefsArquivo(), "r");
  assert(f && fscanf(f, "aspecto %d", &modo) == 1);
  fclose(f);
  return modo;
}

static void esperarCartaoProporcao(void) {
  stepFrames(50, 1.0f / 60.0f);
  renderFrame(1.0f / 60.0f);
  assert(!aspIlha.ativa && opcoes.p5.estado == M21_ABERTO && opn.id == OP_PROPORCAO);
  assert(visivel && botao == PLR_OPTIONS && !barraFoco);
}

static void testeFimMarcadorTV(void) {
  player_shot_estado(mockNow, 1122, 3430, 1, PLR_OPTIONS, 0, 0);
  // O trecho acaba com o foco na correção. OK não fecha nem vota.
  int envio = ajustes_rapido_op("introEnvioLocal");
  assert(ajustes_rapido_passo(envio, 1) && ajustes_intro_envio());
  marcadorVigente = 1;
  opcoesAbrir(0, OP_CORRIGIR_MARCADOR);
  float altura = opnDestino().h;
  assert(opnTem(OP_CORRIGIR_MARCADOR) && opnHabilitado(opn.id));
  marcadorVigente = 0;
  stepFrames(50, 1.0f / 60.0f);
  renderFrame(1.0f / 60.0f);
  assert(opnDestino().h == altura && opn.id == OP_CORRIGIR_MARCADOR && !opnHabilitado(opn.id));
  sendKey(SDLK_RETURN, 0);
  assert(opcoesAberta() && !contribDialogo);
  sendKey(SDLK_DOWN, 0);
  assert(opn.id == OP_MARCAR);
  opcoesFecharAgora();
  assert(!opnTem(OP_CORRIGIR_MARCADOR));
  assert(ajustes_rapido_passo(envio, 1) && !ajustes_intro_envio());
}

static void testeProporcaoTV(void) {
  const int anterior = player_aspecto();
  char ep[384];
  rotuloEpisodioTV(ep, sizeof ep);
  assert(strstr(ep, "T1 E4 · ") == ep);
  player_aspecto_definir(PLR_ASP_ORIGINAL);
  player_shot_estado(mockNow, 1122, 3430, 1, PLR_OPTIONS, 0, 0);
  assert(opnCabe());
  sendKey(SDLK_RETURN, 0);
  esperarCartaoProporcao();

  // O mesmo OK da TV pode chegar mais de uma vez, mesmo com repeat = 0.
  SDL_Event ok = { .type = SDL_KEYDOWN };
  ok.key.keysym.sym = SDLK_RETURN;
  player_evento(&ok);
  assert(aspIlha.ativa && aspectoVideo() == PLR_ASP_ORIGINAL && !visivel);
  sendKey(SDLK_RIGHT, 0);
  assert(aspectoVideo() == PLR_ASP_CROP && player_aspecto() == PLR_ASP_ORIGINAL);
  assert(areaVideoLegenda().w > NV_TELA_W);
  player_evento(&ok);
  ok.type = SDL_KEYUP;
  player_evento(&ok);
  sendKey(SDLK_RETURN, 1);
  sendKey(SDLK_RIGHT, 1);
  assert(aspIlha.ativa && aspectoVideo() == PLR_ASP_CROP);
  assert(prefsGravar() && proporcaoSalva() == PLR_ASP_ORIGINAL);
  sendKey(SDLK_ESCAPE, 0);
  assert(aspectoVideo() == PLR_ASP_ORIGINAL && areaVideoLegenda().w <= NV_TELA_W);
  esperarCartaoProporcao();

  // Sem recorte, o modo Crop não pode aparecer nem ser salvo.
  mockRecorte = 0;
  assert(!modoDisponivel(PLR_ASP_CROP) && modoDisponivel(PLR_ASP_FIT_LARGURA));
  sendKey(SDLK_RIGHT, 0);
  assert(aspectoVideo() == PLR_ASP_FIT_LARGURA && proporcaoSalva() == PLR_ASP_ORIGINAL);
  stepFrames(30, 1.0f / 60.0f);
  renderFrame(1.0f / 60.0f);
  assert(!opcoesAberta() && player_opcoes_aberta() && player_cima_dele());
  assert(spyN >= 1 && spyAlvos[0].ativar == opnAspectoClique && spyAlvos[0].a == 1);
  sendKey(SDLK_KP_ENTER, 0);
  assert(player_aspecto() == PLR_ASP_FIT_LARGURA && proporcaoSalva() == PLR_ASP_FIT_LARGURA);
  mockRecorte = 1;
  esperarCartaoProporcao();

  // As setas do cartão são clicáveis. Clicar no vídeo cancela sem pausar.
  int seta = 0;
  for (int i = 0; i < spyN; i++) if (spyAlvos[i].ativar == opnAtivarPt &&
      spyAlvos[i].a == OP_PROPORCAO && spyAlvos[i].b == -1) {
    spyAlvos[i].ativar(spyAlvos[i].a, spyAlvos[i].b);
    seta++;
  }
  assert(seta == 1 && aspIlha.ativa && aspectoVideo() == PLR_ASP_FIT_ALTURA);
  renderFrame(1.0f / 60.0f);
  assert(spyN == 1 && spyAlvos[0].ativar == opnAspectoClique);
  spyAlvos[0].ativar(spyAlvos[0].a, spyAlvos[0].b);
  assert(tocando && aspectoVideo() == PLR_ASP_FIT_LARGURA);
  esperarCartaoProporcao();

  // A própria cápsula, após a animação, tem prioridade sobre o fundo.
  ponteiro_teste_toque(1);
  sendKey(SDLK_RETURN, 0);
  for (int i = 0; i < 60; i++) renderFrame(1.0f / 60.0f);
  ponteiro_desenhar();
  GfxRect ilha;
  const PonteiroAlvo *alvos;
  int n = ponteiro_teste_lista(&alvos);
  assert(plrilha_rect(&ilha) && ilha.w > 300.0f);
  int hit = ponteiro_teste_hit(ilha.x + ilha.w * 0.5f, ilha.y + ilha.h * 0.5f);
  assert(hit >= 0 && hit < n && alvos[hit].ativar == opnAspectoClique && alvos[hit].a == 0);
  alvos[hit].ativar(alvos[hit].a, alvos[hit].b);
  ponteiro_teste_toque(0);
  assert(!aspIlha.ativa && tocando && aspectoVideo() == PLR_ASP_FIT_LARGURA);
  esperarCartaoProporcao();

  // Antes da duração chegar, o cartão de reinício não recebe foco nem clique.
  esperandoFonte = 1;
  opn.id = OP_PERDI;
  sendKey(SDLK_LEFT, 0);
  opnFocarPt(OP_COMECAR, 0);
  opnAtivarPt(OP_COMECAR, 0);
  assert(opn.id == OP_PERDI);
  opcoesDesenhar(mockNow);
  for (int i = 0; i < spyN; i++)
    assert(spyAlvos[i].ativar != opnAtivarPt || spyAlvos[i].a != OP_COMECAR);
  esperandoFonte = 0;
  sendKey(SDLK_UP, 0);
  assert(opn.id == OP_PROPORCAO);

  // Resposta durante a fusão reduzida, expiração sem entrada e OK atrasado.
  assert(ajustes_shot_valor("animacoes", 1));
  renderFrame(1.0f / 60.0f);
  sendKey(SDLK_LEFT, 0);
  assert(opcoes.p5.reduzida && aspIlha.ativa);
  sendKey(SDLK_AC_BACK, 0);
  esperarCartaoProporcao();
  sendKey(SDLK_LEFT, 0);
  mockNow = aspIlha.ate;
  sendKey(SDLK_RETURN, 0);
  assert(!aspIlha.ativa && proporcaoSalva() == PLR_ASP_FIT_LARGURA);
  esperarCartaoProporcao();
  sendKey(SDLK_RIGHT, 0);
  mockNow = aspIlha.ate;
  opcoesAtualizar(1.0f / 60.0f, mockNow);
  assert(!aspIlha.ativa && aspectoVideo() == PLR_ASP_FIT_LARGURA);
  esperarCartaoProporcao();
  sendKey(SDLK_LEFT, 0);
  player_shot_recuperacao(1, mockNow, 4000);
  sendKey(SDLK_RETURN, 0);
  assert(!player_opcoes_aberta() && proporcaoSalva() == PLR_ASP_FIT_LARGURA);
  player_shot_recuperacao(0, mockNow, 0);

  // A lista ampliada na TV também abre a prévia e devolve o foco.
  gfx_escala_ui_definir(1.2f);
  assert(osdNovo() && !opnCabe());
  player_shot_estado(mockNow, 1122, 3430, 1, PLR_OPTIONS, 0, 0);
  sendKey(SDLK_RETURN, 0);
  esperarCartaoProporcao();
  sendKey(SDLK_SPACE, 0);
  assert(aspIlha.ativa && aspectoVideo() == PLR_ASP_FIT_LARGURA);
  sendKey(SDLK_RIGHT, 0);
  assert(aspectoVideo() == PLR_ASP_ORIGINAL);
  SDL_Event voltar = { .type = SDL_KEYDOWN };
  voltar.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_BACK;
  player_evento(&voltar);
  esperarCartaoProporcao();
  player_evento(&voltar);
  voltar.type = SDL_KEYUP;
  player_evento(&voltar);
  assert(opcoes.p5.estado == M21_ABERTO && opcoes.focoId == OP_PROPORCAO);
  sendKey(SDLK_LEFT, 0);
  opcoesFecharAgora();
  assert(!player_opcoes_aberta() && aspectoVideo() == PLR_ASP_FIT_LARGURA);
  gfx_escala_ui_definir(1.0f);
  assert(ajustes_shot_valor("animacoes", 0));
  player_aspecto_definir(anterior);
}

static void testeVoltarOpcoesTV(void) {
  simularPausa = 1;
  pausaRecebida = 0;
  player_shot_estado(mockNow, 1122, 3430, 1, PLR_OPTIONS, 0, 0);
  sendKey(SDLK_RETURN, 0);
  esperarCartaoProporcao();
  opn.id = OP_PERDI;
  sendKey(SDLK_RETURN, 0);
  assert(perdiAberto && pausaRecebida && !tocando && mtv.origem == OP_PERDI + 1);
  stepFrames(32, 1.0f / 60.0f);
  sendKey(SDLK_ESCAPE, 0);
  stepFrames(40, 1.0f / 60.0f);
  assert(!perdiAberto && opcoesAberta() && opn.id == OP_PERDI && !tocando);
  sendKey(SDLK_UP, 0);
  assert(opn.id == OP_PROPORCAO);
  for (int i = 0; i < OP_N && opn.id != OP_MAIS; i++) sendKey(SDLK_DOWN, 0);
  assert(opn.id == OP_MAIS);
  sendKey(SDLK_RETURN, 0);
  assert(central_aberta() && !visivel);
  sendKey(SDLK_ESCAPE, 0);
  stepFrames(24, 1.0f / 60.0f);
  assert(opcoesAberta() && opn.id == OP_MAIS && anim <= 0.001f);
  assert(opcoes.p5.curRaio == opcoes.p5.rDestino);
  SDL_Event voltar = { .type = SDL_KEYDOWN };
  voltar.key.keysym.sym = SDLK_DELETE;
  player_evento(&voltar);
  stepFrames(40, 1.0f / 60.0f);
  player_evento(&voltar);  // um único Voltar retido não fecha a barra
  voltar.type = SDL_KEYUP;
  player_evento(&voltar);
  assert(!player_opcoes_aberta() && visivel && botao == PLR_OPTIONS && !barraFoco && anim > 0.5f);
  sendKey(SDLK_UP, 0);
  assert(barraFoco);
  sendKey(SDLK_RETURN, 0);
  assert(tocando && !pausaRecebida && !pausaPessoa);
  simularPausa = 0;
  // A pausa grava progresso de verdade no perfil temporário. O próximo
  // teste reabre a mesma série com posição inicial e busca independentes.
  char chave[128];
  prog_chave(chave, sizeof chave, item()->imdb, epT, epE);
  prog_remover(chave);
}

static void testeRetomadaPendente(void) {
  int aplicada = retomadaAplicada;
  double alvo = retomarFonteSeg;
  player_definir_retomada_fonte(1122.5);
  retomadaAplicada = 0;
  assert(player_retomada_fonte_pendente() == 1122.5);
  retomadaAplicada = 1;
  assert(player_retomada_fonte_pendente() < 0.0);
  retomadaAplicada = aplicada; retomarFonteSeg = alvo;
}

static void testeFalhaSemAddon(void) {
  static Stream st[2];
  for (int i = 0; i < 2; i++) {
    snprintf(st[i].url, sizeof st[i].url, "https://example.invalid/%d.mkv", i);
    st[i].altura = 1080; st[i].fileIdx = -1;
  }
  for (int n = 0; n <= 2; n++) {
    char dica[640], corpo[640];
    stream_definir_lista(st, n);
    if (n) stream_definir_atual(0);
    player_erro_fonte();
    erroDicaTv(dica, sizeof dica); erroCorpoExibido(corpo, sizeof corpo);
    assert(!strstr(dica, "celular") && !strstr(corpo, "celular"));
    assert(erroBotaoTipo(0) == (n == 2 ? ERRO_BTN_PROXIMA : ERRO_BTN_FONTES));
    assert(strstr(dica, n == 2 ? "próxima fonte" : "Abra Fontes"));
    assert((strstr(erroTitulo, "Falta um add-on") != NULL) == !n);
    player_limpar_erro_fonte();
  }
  player_erro_fonte_motivo("Falha específica", "Instrução específica");
  assert(!strcmp(erroTitulo, "Falha específica") && !strcmp(erroDica, "Instrução específica"));
  player_limpar_erro_fonte();
  stream_definir_lista(st, 0);
}

static void testeAvaliacaoNoFim(void) {
  eofDesde = -1.0;
  assert(tempoEscolhaEof(1, 0) == 0);
  assert(tempoEscolhaEof(4, 1) < 0);
  assert(tempoEscolhaEof(35, 1) < 0);
  assert(tempoEscolhaEof(36, 0) == 3);
  assert(tempoEscolhaEof(43, 0) == 10);
  // Sair do fim durante a avaliacao nao transfere a pausa para outra fonte.
  assert(tempoEscolhaEof(44, 1) < 0);
  eofDesde = -1.0;
  assert(tempoEscolhaEof(50, 0) == 0);
  assert(tempoEscolhaEof(60, 0) == 10);
  eofDesde = -1.0;
}

int main(void) {
  testeAvaliacaoNoFim();
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);

  writeFile(dados, "ajustes.txt",
            "idioma 0\n"
            "animacoes 0\n"
            "vidroLocal 1\n"
            "vidroContornoLocal 0\n"
            "relogioTelaLocal 0\n"
            "escalaTextoLocal 2\n"
            "relogioPosLocal 0\n"
            "classifPlayerLocal 1\n"
            "marcarCenaLocal 0\n"
            "oQuePerdiLocal 0\n"
            "chaptersKindsLocal 7\n");
  writeFile(dados, "gemini.txt", "AIzaSyTestKeyForLote1CoreVerification\n");
  writeFile(dados, "perfis.txt", "1\t0\t1\t0\t#2E7CF6\tAna\t\t\t0\n");
  writeFile(dados, "perfil.txt", "1\n");
  dados_iniciar("deploy/app/art");

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *w = SDL_CreateWindow("f11-lote1-core", 0, 0, 64, 64,
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(w);
  assert(gl != NULL);
  SDL_GL_SetSwapInterval(0);

  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, NV_TELA_W, NV_TELA_H, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                         GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, NV_TELA_W, NV_TELA_H);
  gfx_tamanho_alvo(NV_TELA_W, NV_TELA_H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(32);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");

  player_dir(dados);
  ajustes_dir(dados);
  ajustes_iniciar();
  ajustes_shot_valor("escalaTextoLocal", 2);
  ajustes_shot_valor("chaptersKindsLocal", 7);
  // A linha de formato da prancha F11-02 (o padrao de fabrica segue nas marcas).
  ajustes_shot_valor("plrFormatoLocal", PLR_FMT_TEXTO);
  ajustes_shot_valor("plrFormatoPosLocal", PLR_POS_ABAIXO);
  gfx_escala_txt_definir(1.0f);
  gfx_escala_ui_definir(1.0f);
  ajustes_definir_vidro(1);
  perfis_carregar_ativo();
  assert(perfis_item_ativo() != NULL);
  assert(strcmp(perfis_item_ativo()->nome, "Ana") == 0);
  assert(ajustes_plr_formato_pos() == PLR_POS_ABAIXO && ajustes_plr_formato() == PLR_FMT_TEXTO);
  assert(ajustes_perdi() == 1);
  assert(ajustes_marcar_cena() == 1);

  // Desligar e religar durante a espera offline cancela a autorizacao antiga,
  // mesmo se o worker nao acordar entre as duas mudancas.
  {
    int op = ajustes_rapido_op("introEnvioLocal");
    assert(op >= 0 && !ajustes_intro_envio());
    assert(ajustes_rapido_passo(op, 1) && ajustes_intro_envio());
    char linha[512];
    snprintf(linha, sizeof linha,
             "{\"skipId\":\"aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa\",\"subtipo\":\"op\","
             "\"mal\":5114,\"episodio\":1,\"tipo\":1,\"ini\":10000,\"fim\":90000,"
             "\"perfil\":%d,\"voto\":-1,\"feito\":0,\"criado\":%lld,\"proxima\":%lld}\n",
             perfis_ativo(), (long long)time(NULL), (long long)time(NULL) + 900);
    assert(dados_gravar("skip-voto-fila.jsonl", linha));
    assert(ajustes_rapido_passo(op, 1) && !ajustes_intro_envio());
    assert(ajustes_rapido_passo(op, 1) && ajustes_intro_envio());
    char *fila = dados_ler("skip-voto-fila.jsonl");
    assert(!fila || !fila[0]);
    free(fila);
    assert(ajustes_rapido_passo(op, 1) && !ajustes_intro_envio());
  }

  {
    struct tm lt;
    time_t t = time(NULL);
    localtime_r(&t, &lt);
    lt.tm_hour = 21;
    lt.tm_min = 20;
    lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt));
  }

  CatItem itemSer;
  setupSeries(&itemSer, 1);
  testeRetomadaPendente();
  testeFalhaSemAddon();
  setupSeries(&itemSer, 1);

  // 1. Filme tocando com o OSD fechado: so o video, sem relogio (dono, 22/12/2026).
  player_shot_esconder();
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  assert(plrilha_rect(NULL) == 0);

  // 2. P1 Island expansion ("Termina as") + P6d technical toast
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  GfxRect rP1 = {0};
  int temFim = 0;
  float txtX = 0.0f, fimX = 0.0f;
  assert(plrilha_rect(&rP1) == 1);
  plrilha_shot_linha(&txtX, &fimX, &temFim);
  assert(temFim == 1);
  assert(rP1.w > 220.0f);
  assert(fabsf((rP1.x + rP1.w) - 1872.0f) <= 2.0f);

  player_shot_toast(mockNow, "Dolby Vision sem compatibilidade nesta TV.", "aj_sparkles", 1, 0);
  for (int i = 0; i < 45; i++) renderFrame(1.0f / 60.0f);
  GfxRect rP6d = {0};
  assert(plrilha_rect(&rP6d) == 1);
  assert(rP6d.w > 340.0f);
  assert(fabsf((rP6d.x + rP6d.w) - 1872.0f) <= 2.0f);
  assert(strcmp(player_shot_toast_texto(mockNow), "Dolby Vision sem compatibilidade nesta TV.") == 0);
  toastAte = 0; toastTexto[0] = 0;
  player_shot_esconder();
  for (int i = 0; i < 40; i++) renderFrame(1.0f / 60.0f);

  // 3. Revela na TV. O ponteiro, a navegação e o desenho leem a mesma ordem.
  {
    PlrAcao ac[PLR_NBTNS];
    int n = transporteAcoes(ac);
    assert(osdRevela());
    assert(n == 6);
    assert(ac[0].id == PLR_OPTIONS && ac[1].id == PLR_FONTES && ac[2].id == PLR_EPISODIOS &&
           ac[3].id == PLR_CC && ac[4].id == PLR_AUDIO && ac[5].id == PLR_PROXIMO);
    assert(!transporteHabilitado(PLR_PLAY));
    assert(strcmp(rotuloBotao(PLR_CC), "Legendas") == 0);

    ParteArq arqs[3];
    PartesLista pl;
    char alvo[64];
    memset(arqs, 0, sizeof arqs);
    memset(&pl, 0, sizeof pl);
    for (int pi = 0; pi < 3; pi++) {
      arqs[pi].id = pi + 1;
      arqs[pi].tipo = PARTE_EP;
      snprintf(arqs[pi].nome, sizeof arqs[pi].nome, "Part %d.mkv", pi + 1);
    }
    pl.estado = PARTES_PRONTO;
    pl.n = 3;
    pl.arq = arqs;
    pl.atual = 1;
    alvoStream(alvo, sizeof alvo);
    partes_sessao_iniciar(alvo, &pl, 1);
    int nPartes = transporteAcoes(ac);
    assert(nPartes == 8);
    assert(ac[2].id == PLR_PARTE_ANT && ac[3].id == PLR_PARTE_PROX);
    partes_sessao_parar("test");
  }

  mockPonteiro = 1;
  for (int esq = 0; esq <= 1; esq++) for (int acima = 0; acima <= 1; acima++) {
    assert(ajustes_shot_valor("plrBotoesLadoLocal", esq));
    assert(ajustes_shot_valor("plrInfoPosLocal", acima));
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_CC, 1, 0);
    renderFrame(1.0f / 60.0f);
    SpyAlvo cc = {0}, audio = {0}, bar = {0};
    assert(findSpyBtn(PLR_CC, &cc) && findSpyBtn(PLR_AUDIO, &audio));
    assert(!findSpyBtn(PLR_PLAY, NULL) && !findSpyBtn(PLR_OPTIONS, NULL));
    assert(findSpyBar(&bar));
    assert(fabsf(bar.x - 156) < 0.5f && fabsf(bar.w - 1596) < 0.5f);
    assert(fabsf(bar.y + bar.h / 2 - 902) < 0.5f && bar.h == 64);
    assert(cc.x == (esq ? 248 : 1600) && cc.y == 938 && cc.w == 72 && cc.h == 72);
    assert(audio.x - cc.x == (esq ? -92 : 92));
    int seta = 0;
    for (int j = 0; j < spyN; j++) if (spyAlvos[j].ativar == ponteiroRevelar) {
      assert(spyAlvos[j].x + spyAlvos[j].w * 0.5f == (esq ? 356 : 1564));
      seta++;
    }
    assert(seta == 1);
    if (acima) ponteiroRevelar(0, 0); else sendKey(SDLK_DOWN, 0);
    assert(!barraFoco && botao == PLR_CC);
    for (int i = 0; i < 21; i++) renderFrame(1.0f / 60.0f);
    SpyAlvo opt = {0};
    assert(findSpyBtn(PLR_OPTIONS, &opt) && opt.x == (esq ? 524 : 1324));
    assert(findSpyBtn(PLR_CC, &cc) && cc.x == (esq ? 248 : 1600));
    assert(!findSpyBtn(PLR_PLAY, NULL));
    assert(osdn.foco[PLR_CC].x > 0.98f);
    sendKey(SDLK_RETURN, 0);
    assert(player_pediu_faixas() == 2);
    sendKey(esq ? SDLK_LEFT : SDLK_RIGHT, 0);
    assert(botao == PLR_AUDIO);
    sendKey(SDLK_RETURN, 0);
    assert(player_pediu_faixas() == 1);
    assert(tocando);
    sendKey(esq ? SDLK_LEFT : SDLK_RIGHT, 0);
    assert(botao == PLR_PROXIMO);
    sendKey(esq ? SDLK_LEFT : SDLK_RIGHT, 1);
    assert(botao == PLR_PROXIMO);
    for (int i = 0; i < 6; i++) sendKey(esq ? SDLK_RIGHT : SDLK_LEFT, 0);
    assert(botao == PLR_OPTIONS);
    renderFrame(1.0f / 60.0f);
    sendKey(SDLK_UP, 0);
    assert(barraFoco);
    renderFrame(1.0f / 60.0f);
    assert(osdn.saida > 0 && osdn.saida < 1 && osdn.anterior == PLR_OPTIONS);
    assert(osdn.extra[PLR_OPTIONS] > 0 && !findSpyBtn(PLR_OPTIONS, NULL));
    for (int i = 0; i < 8; i++) renderFrame(1.0f / 60.0f);
    assert(!osdn.saida && !osdn.extra[PLR_OPTIONS]);
    sendKey(SDLK_DOWN, 0);
    assert(!barraFoco && botao == PLR_CC);
    sendKey(SDLK_DOWN, 0);
    assert(!visivel);
    sendKey(SDLK_UP, 0);
    assert(visivel && barraFoco);
    renderFrame(1.0f / 60.0f);
    sendKey(SDLK_ESCAPE, 0);
    renderFrame(1.0f / 60.0f);
    assert(!visivel && osdn.botao == -1 && !findSpyBar(NULL) && !findSpyBtn(PLR_CC, NULL));
    sendKey(SDLK_DOWN, 0);
    renderFrame(1.0f / 60.0f);
    assert(visivel && !barraFoco && osdn.botao == PLR_CC && osdn.abriu == mockNow);
    assert(!findSpyBtn(PLR_OPTIONS, NULL) && osdn.foco[PLR_AUDIO].x == 0.0f);
  }
  assert(ajustes_shot_valor("plrBotoesLadoLocal", 0));
  assert(ajustes_shot_valor("plrInfoPosLocal", 0));
  {
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_CC, 1, 1);
    for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
    SpyAlvo bar = {0};
    assert(findSpyBar(&bar) && bar.y + bar.h * 0.5f == 902);
    assert(!findSpyBtn(PLR_CC, NULL));
    assert(bar.x == barraPtrX && bar.w == barraPtrW);
    mockX = bar.x + bar.w * 0.5f;
    mockToque = 1;
    ponteiroBuscar(0, 0);
    assert(scrubbing && fabsf(posSeg - 1715.0f) < 0.1f);
    mockX = bar.x + bar.w;
    ponteiroBuscar(0, 0);
    assert(fabsf(posSeg - 3430.0f) < 0.1f);
    mockX = bar.x;
    ponteiroBuscar(0, 0);
    assert(fabsf(posSeg) < 0.1f);
    cancelarSalto();
    mockToque = 0;
    assert(fabsf(posSeg - 1122) < 1);
    sendKey(SDLK_RETURN, 0); assert(!tocando);
    sendKey(SDLK_RETURN, 1); assert(!tocando);
    sendKey(SDLK_RETURN, 0); assert(tocando);
    sendKey(SDLK_DOWN, 0);
    sendKey(SDLK_PAUSE, 0); assert(!tocando && barraFoco);
    sendKey(SDLK_PAUSE, 0); assert(tocando && barraFoco);
    sendKey(SDLK_RIGHT, 0);
    assert(scrubbing && barraFoco);
    sendKey(SDLK_DOWN, 0);
    assert(!scrubbing && !barraFoco && botao == PLR_CC);
    sendKey(SDLK_RIGHT, 0);
    sendKey(SDLK_RETURN, 0);
    assert(player_pediu_faixas() == 1);
    player_shot_ep(1, 5, "Episódio 5", itemSer.meta);
    player_shot_foco(PLR_AUDIO, 0);
    sendKey(SDLK_RIGHT, 0);
    assert(botao == PLR_PROXIMO && !transporteHabilitado(botao));
    OsdnLeitura l;
    osdnLeitura(&l, botao, 1);
    assert(!l.reservarMini && !l.mini && strcmp(l.valor, i18n("Fim da temporada")) == 0);
    player_shot_foco(PLR_AUDIO, 0);
    for (int i = 0; i < 18; i++) renderFrame(1.0f / 60.0f);
    SpyAlvo fim = {0};
    assert(findSpyBtn(PLR_PROXIMO, &fim));
    fim.focar(fim.a, fim.b);
    assert(botao == PLR_PROXIMO && !barraFoco);
    fim.ativar(fim.a, fim.b);
    sendKey(SDLK_RETURN, 0);
    assert(!trocaEpisodio && !pedProxE);
    player_shot_ep(1, 4, itemSer.nomeEpisodio, itemSer.meta);
  }
  {
    // Texto longo, ampliação e movimento reduzido não deslocam o alvo de busca.
    SpyAlvo bar = {0}, cc = {0};
    assert(ajustes_shot_valor("animacoes", 1));
    gfx_escala_ui_definir(1.2f);
    player_shot_video(0);  // preserva a duração longa em vez dos 57 min do vídeo simulado
    player_shot_estado(mockNow, 3901.0f, 45231.0f, 1, PLR_CC, 1, 0);
    renderFrame(1.0f / 60.0f);
    assert(osdRevela() && findSpyBar(&bar));
    assert(duracaoSeg == 45231.0f && bar.x > 156 && bar.w == barraPtrW);
    sendKey(SDLK_DOWN, 0);
    renderFrame(1.0f / 60.0f);
    assert(findSpyBtn(PLR_CC, &cc) && findSpyBtn(PLR_OPTIONS, NULL));
    assert(cc.y > bar.y + bar.h && fabsf(cc.y - 758.0f) < 0.1f);
    assert(osdn.foco[PLR_CC].v == 0 && osdn.toque.x == 0);
    IntroTrecho abertura = { .inicio = 10, .fim = 90, .tipo = INTRO_ABERTURA };
    intro_shot_definir(&abertura, 1);
    player_shot_estado(mockNow, 20.0f, 3430.0f, 1, PLR_CC, 1, 0);
    for (int i = 0; i < 16; i++) renderFrame(1.0f / 60.0f);
    SpyAlvo pular = {0};
    for (int i = 0; i < spyN; i++) if (spyAlvos[i].focar == ponteiroSkip) pular = spyAlvos[i];
    assert(pular.w > 0 && pular.y + pular.h < bar.y);
    sendKey(SDLK_UP, 0); assert(skipFoco);
    sendKey(SDLK_DOWN, 0); assert(!skipFoco && barraFoco);
    pular.focar(pular.a, pular.b); assert(skipFoco);
    sendKey(SDLK_RETURN, 0); assert(!skipFoco && posSeg >= 89);
    intro_shot_definir(NULL, 0);
    MkvCap caps[] = {{0, "Início"}, {310, "Despertar"}};
    player_shot_capitulos(mockNow, caps, 2, 0, 0);
    for (int i = 0; i < 12; i++) renderFrame(1.0f / 60.0f);
    int alvoCap = 0;
    for (int i = 0; i < spyN; i++) if (spyAlvos[i].ativar == ponteiroAbrirCapitulos) alvoCap++;
    assert(alvoCap == 1);
    sendKey(SDLK_ESCAPE, 0); renderFrame(1.0f / 60.0f);
    for (int i = 0; i < spyN; i++) assert(spyAlvos[i].ativar != ponteiroAbrirCapitulos);
    player_shot_capitulos(mockNow, NULL, 0, 0, 0);
    gfx_escala_ui_definir(1.5f);
    assert(!osdRevela());
    gfx_escala_ui_definir(1);
    player_shot_video(1);
    assert(ajustes_shot_valor("animacoes", 0));
  }
  testeFimMarcadorTV();
  testeProporcaoTV();
  mockPonteiro = 0;
  testeVoltarOpcoesTV();

  // Verifica também a lista com rolagem do OSD clássico.
  osdnVar = 5;
  // 4. Folha Opcoes: open, suppress Island, UP/DOWN, repeat guard, gating, actions, Central round-trip, Back
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
  sendKey(SDLK_RETURN, 0);
  assert(opcoesAberta());
  assert(fabsf(opcoes.p5.destino.w - 640.0f) < 0.5f);
  assert(fabsf(opcoes.p5.destino.x - 1232.0f) < 0.5f);
  assert(fabsf(opcoes.p5.destino.y - 31.0f) < 0.5f);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(opcoes.p5.estado == M21_ABERTO);
  assert(opcoes.ultimoN == 9);
  assert(fabsf(opcoes.p5.destino.h - 781) < 0.5f);
  {
    float y[OP_N], h[OP_N], total;
    opcoesLayoutMedidas(opcoes.ultimoItens, opcoes.ultimoN, NULL, y, h, &total);
    assert(y[0] == 41 && h[0] == 55 && y[1] - y[0] == 59);
    assert(h[8] == 78 && y[8] + h[8] == total && total == 673);
  }
  {
    GfxRect rSup = {0};
    assert(plrilha_rect(&rSup) == 0);
  }

  // Repeat guard on Enter + non-repeat activation on OP_PROPORCAO
  {
    int aspAntes = aspecto;
    sendKey(SDLK_RETURN, 1);
    assert(aspecto == aspAntes);
    sendKey(SDLK_RETURN, 0);
    assert(aspecto != aspAntes);
  }

  // OP_COMECAR restarts position cleanly via ativarAcaoInterna (removed from 6-btn row)
  sendKey(SDLK_DOWN, 0);
  assert(opcoes.ultimoItens[opcoes.foco] == OP_COMECAR);
  sendKey(SDLK_RETURN, 0);
  assert(posSeg == 0.0f);
  video_buscar(1122.0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(!opcoesAberta());

  // P1-05: Pointer layer, absorber, row hover callback + OP_ESTAT sheet/pin integration
  mockPonteiro = 1;
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
  sendKey(SDLK_RETURN, 0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(opcoes.p5.estado == M21_ABERTO);
  assert(spyCamadaCount > 0);
  assert(spyN >= 3);
  assert(spyAlvos[0].ativar == opcoesPonteiroFechar);
  assert(spyAlvos[1].focar == NULL && spyAlvos[1].ativar == NULL);
  assert(fabsf(spyAlvos[1].x - opcoes.ultimoRect.x) < 0.5f);
  assert(fabsf(spyAlvos[1].w - opcoes.ultimoRect.w) < 0.5f);
  {
    int foundRow = 0;
    for (int i = 2; i < spyN; i++) {
      if (spyAlvos[i].ativar == opcoesPonteiroAtivar) {
        assert(spyAlvos[i].focar == opcoesPonteiroFocar);
        if (spyAlvos[i].a == 3) {
          spyAlvos[i].focar(spyAlvos[i].a, 0);
          assert(opcoes.foco == 3);
          foundRow = 1;
          break;
        }
      }
    }
    assert(foundRow == 1);
  }
  mockPonteiro = 0;

  while (opcoes.ultimoItens[opcoes.foco] != OP_ESTAT) {
    sendKey(opcoes.ultimoItens[opcoes.foco] < OP_ESTAT ? SDLK_DOWN : SDLK_UP, 0);
  }
  assert(!estatvivo_aberto() && !estatvivo_fixado());
  sendKey(SDLK_RETURN, 0);
  assert(!opcoesAberta());
  assert(estatvivo_aberto());
  {
    SDL_Event evPin;
    memset(&evPin, 0, sizeof evPin);
    evPin.type = SDL_KEYDOWN;
    evPin.key.keysym.sym = SDLK_DOWN;
    SDL_Delay(620);
    assert(estatvivo_evento(&evPin, 0));
    assert(!estatvivo_aberto() && estatvivo_fixado());
  }
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
  for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
  sendKey(SDLK_RETURN, 0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  while (opcoes.ultimoItens[opcoes.foco] != OP_ESTAT) sendKey(SDLK_DOWN, 0);
  sendKey(SDLK_RETURN, 0);
  assert(!estatvivo_aberto() && !estatvivo_fixado());
  assert(opcoesAberta());

  // P1-07 + P1-03: OP_MAIS hides OSD behind Central, "< Opcoes" + opcoesvoltar keeps x1872 fixed
  while (opcoes.ultimoItens[opcoes.foco] != OP_MAIS) sendKey(SDLK_DOWN, 0);
  sendKey(SDLK_RETURN, 0);
  assert(!opcoesAberta());
  assert(central_aberta());
  assert(central_veio_de_opcoes() == 1);
  assert(fabsf(central_rotulo_w() - ((640.0f - 2.0f * 20.0f - 10.0f * (3 - 1)) / 3.0f - 24.0f)) < 0.01f);
  assert(central_previa_altura() > 0.0f && central_previa_altura() < NV_TELA_H);
  assert(!visivel && anim <= 0.001f);
  for (int i = 0; i < 15; i++) {
    renderFrame(1.0f / 60.0f);
    assert(anim <= 0.001f);
    assert(seekAnim <= 0.001f);
  }
  sendKey(SDLK_ESCAPE, 0);
  assert(!central_aberta());
  renderFrame(1.0f / 60.0f);
  assert(opcoesAberta());
  assert(opcoes.ultimoItens[opcoes.foco] == OP_MAIS);
  assert(opcoes.voltarAtivo == 1);
  assert(anim <= 0.001f);
  renderFrame(0.06f);
  assert(opcoes.voltarAtivo == 1);
  assert(fabsf(opcoes.ultimoRect.x - 1232.0f) < 0.01f);
  assert(fabsf((opcoes.ultimoRect.x + opcoes.ultimoRect.w) - 1872.0f) < 0.01f);
  for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
  assert(opcoes.voltarAtivo == 0);
  sendKey(SDLK_ESCAPE, 0);
  for (int i = 0; i < 30; i++) renderFrame(1.0f / 60.0f);
  assert(!opcoesAberta());
  assert(aberto && !saindo);

  // Movie hides OP_NESTE (8 items)
  setupSeries(&itemSer, 0);
  {
    osdnVar = 0;
    assert(!transporteHabilitado(PLR_PROXIMO) && !transporteHabilitado(PLR_PLAY));
    assert(transporteHabilitado(PLR_CC) && transporteHabilitado(PLR_AUDIO));
    OsdnLeitura l;
    osdnLeitura(&l, PLR_PROXIMO, 0);
    assert(!strcmp(l.valor, i18n("Indisponível")));
    osdnVar = 5;
    int mvItens[OP_N];
    int mvN = opcoesItensVisiveis(mvItens);
    assert(mvN == 8);
    for (int i = 0; i < mvN; i++) assert(mvItens[i] != OP_NESTE);
  }
  setupSeries(&itemSer, 1);
  assert(!player_retomar_pergunta_aberta());

  // 5. Active scrub + Back cancels scrub (cancelarSalto)
  player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 1, 0);
  for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
  assert(barraFoco == 1);
  sendKey(SDLK_RIGHT, 0);
  assert(scrubbing == 1);
  assert(posSeg > 1122.0f);
  sendKey(SDLK_ESCAPE, 0);
  assert(scrubbing == 0);
  assert(fabsf(posSeg - 1122.0f) < 1.0f);
  assert(aberto && !saindo);

  // 6. Chapters row dual time + 150ms focus hold
  {
    MkvCap caps[5] = {
      { 0.0,   "Cold Open" },
      { 310.0, "Despertar" },
      { 754.0, "Refinamento de Macrodados" },
      { 1420.0,"Bem-estar" },
      { 2180.0,"Contingência" },
    };
    player_shot_capitulos(mockNow, caps, 5, 1, 2);
    assert(capFoco == 1 && capSel == 2);
    renderFrame(1.0f / 60.0f);
    assert(fabsf(posSeg - 1122.0f) < 1.0f);
    capUltSel = 2;
    capHeldCap = -1;
    sendKey(SDLK_RIGHT, 0);
    assert(capSel == 3);
    renderFrame(1.0f / 60.0f);
    assert(capUltSel == 3);
    assert(capFocoDesde == mockNow);
    renderFrame(0.05f);
    assert(mockNow - capFocoDesde < 150u);
    renderFrame(0.12f);
    assert(mockNow - capFocoDesde >= 150u);

    // P1-04: 150ms hold only gates uncached capSel requests, never omits base or cached textures
    GLuint dummyCapTex[4] = {0};
    glGenTextures(4, dummyCapTex);
    for (int di = 0; di < 4; di++) {
      unsigned char px[4] = {200, 210, 220, 255};
      glBindTexture(GL_TEXTURE_2D, dummyCapTex[di]);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    memset(spyCapAvail, 0, sizeof spyCapAvail);
    spyCapAvail[1] = dummyCapTex[0];
    spyCapAvail[2] = dummyCapTex[1];
    spyCapAvail[4] = dummyCapTex[2];
    player_shot_thumbs(0, 0, 0, NULL, 0);
    player_shot_capitulos(mockNow, caps, 5, 1, 2);
    renderFrame(1.0f / 60.0f);
    assert(capTexConhecido[1] == 1 && capTexConhecido[2] == 1 && capTexConhecido[3] == 0);

    sendKey(SDLK_RIGHT, 0);
    assert(capSel == 3);
    renderFrame(1.0f / 60.0f);
    {
      int hasBase2 = 0, hasTarget3 = 0;
      for (int k = 0; k < spyCapReqN; k++) {
        if (spyCapReq[k] == 2) hasBase2 = 1;
        if (spyCapReq[k] == 3) hasTarget3 = 1;
      }
      assert(hasBase2 == 1);
      assert(hasTarget3 == 0);
    }
    spyCapAvail[3] = dummyCapTex[3];
    renderFrame(0.16f);
    {
      int hasTarget3 = 0;
      for (int k = 0; k < spyCapReqN; k++) if (spyCapReq[k] == 3) hasTarget3 = 1;
      assert(hasTarget3 == 1);
      assert(capTexConhecido[3] == 1);
    }

    sendKey(SDLK_LEFT, 0);
    sendKey(SDLK_LEFT, 0);
    assert(capSel == 1);
    renderFrame(1.0f / 60.0f);
    {
      int hasCached1 = 0;
      for (int k = 0; k < spyCapReqN; k++) if (spyCapReq[k] == 1) hasCached1 = 1;
      assert(hasCached1 == 1);
    }

    // P2-06: capFoco OK repeat guard
    sendKey(SDLK_RETURN, 1);
    assert(capFoco == 1);
    sendKey(SDLK_RETURN, 0);
    assert(capFoco == 0);

    memset(spyCapAvail, 0, sizeof spyCapAvail);
    player_shot_capitulos(mockNow, caps, 5, 0, 2);
    glDeleteTextures(4, dummyCapTex);
  }

  // 7. Timed motion contracts (P2-03 M1/M2 NV_MOLA_FOCO/DESFOCO + P1-02 + P1-06 + P2-06)
  {
    float aVal = 0.0f, cVal = 0.0f, sVal = 0.0f, capVal = 0.0f, opP = 0.0f, opV = 0.0f;
    int opEst = 0;

    // P1-02: Zero overlap between regular, scrub, and solo-bar time labels across 0..1
    for (int s = 0; s <= 100; s++) {
      float f = (float)s / 100.0f;
      float rA = 0.0f, scA = 0.0f, soA = 0.0f;
      plrTempoAlfas(f, 0, 0.0f, &rA, &scA, &soA);
      assert(!((rA > 0.0f) && (soA > 0.0f)));
      assert(scA == 0.0f);
      plrTempoAlfas(1.0f, 1, f, &rA, &scA, &soA);
      assert(!((rA > 0.0f) && (scA > 0.0f)));
      assert(soA == 0.0f);
    }

    assert(fabsf(PLR_DESLIZE - 46.0f) < 0.01f);

    // Normal M1 NV_MOLA_FOCO/DESFOCO (25/s): ~75% at 55ms, ~95% at 120ms, settled by 320ms
    player_shot_esconder();
    for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
    visivel = 1; ultimoInput = mockNow;
    stepFrames(1, 0.055f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.65f && aVal < 0.85f);
    stepFrames(1, 0.065f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.90f && aVal < 0.99f);
    stepFrames(4, 0.05f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.999f);

    visivel = 0;
    stepFrames(1, 0.045f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal > 0.20f && aVal < 0.45f);
    stepFrames(6, 0.05f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal < 0.001f);

    // Normal M4 320/180
    capFoco = 1; visivel = 1; ultimoInput = mockNow; anim = 1.0f;
    renderFrame(0.08f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(capVal > 0.70f && capVal < 0.90f);
    renderFrame(0.08f);
    renderFrame(0.08f);
    renderFrame(0.09f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(capVal >= 0.999f);
    capFoco = 0;
    renderFrame(0.08f);
    renderFrame(0.08f);
    renderFrame(0.08f);

    // P1-06: Reduced motion 120ms linear fade in player, plrilha, fileiraFormato, voltarReduzida
    assert(ajustes_shot_valor("animacoes", 1));
    assert(playerAnimReduzida() == 1);
    player_shot_esconder();
    for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
    visivel = 1; ultimoInput = mockNow;
    stepFrames(2, 0.03f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(fabsf(aVal - 0.50f) < 0.12f);
    stepFrames(2, 0.04f);
    player_shot_motion_ler(&aVal, &cVal, &sVal, &capVal, &opEst, &opP, &opV);
    assert(aVal >= 0.99f);
    fileiraFormato(mockNow, 24.0f, 30.0f, 0.5f, 0, NULL);

    // P1-06: plrilha 120ms fade (no hard cut)
    {
      GfxRect rp = {0};
      plrilha_shot_reset();
      mockNow += 20;
      plrilha_desenhar(mockNow);
      assert(plrilha_rect(&rp) == 0);
      mockNow += 60;
      plrilha_relogio_p0(1.0f);
      plrilha_desenhar(mockNow);
      assert(plrilha_rect(&rp) == 1);
      // Geometria da capsula D21 (abertura): ancora direita e medida unica de relogiocap.h.
      assert(fabsf(rp.x + rp.w - (NV_TELA_W - REL_MARGEM_D)) <= 2.0f);
      assert(fabsf(rp.y - REL_TOPO) <= 1.0f && fabsf(rp.h - REL_H) <= 1.0f);
      mockNow += 70;
      plrilha_relogio_p0(1.0f);
      plrilha_desenhar(mockNow);
      assert(plrilha_rect(&rp) == 1);
      // Stop requesting: at +60ms (~50% alpha) must still be active, at +130ms must vanish
      mockNow += 60;
      plrilha_desenhar(mockNow);
      assert(plrilha_rect(&rp) == 1);
      mockNow += 70;
      plrilha_desenhar(mockNow);
      assert(plrilha_rect(&rp) == 0);
    }

    opcoesReabrirDeCentral();
    assert(opcoes.voltarReduzida == 1);
    opcoesFecharAgora();
    assert(ajustes_shot_valor("animacoes", 0));

    // P2-06: OP_COMECAR context/duration guard + Folha Opcoes clamp/scroll under reduced NV_VTELA_H
    video_buscar(500.0);
    player_shot_estado(mockNow, 500.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
    for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
    sendKey(SDLK_RETURN, 0);
    for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
    esperandoFonte = 1;
    sendKey(SDLK_DOWN, 0);
    assert(opcoes.ultimoItens[opcoes.foco] == OP_COMECAR);
    sendKey(SDLK_RETURN, 0);
    assert(fabsf(posSeg - 500.0f) < 1.0f);
    assert(opcoesAberta());
    esperandoFonte = 0;
    sendKey(SDLK_RETURN, 0);
    assert(posSeg == 0.0f);
    video_buscar(1122.0);
    for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
    assert(!opcoesAberta());

    gfx_escala_ui_definir(1.5f);
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_OPTIONS, 0, 0);
    for (int i = 0; i < 10; i++) renderFrame(1.0f / 60.0f);
    sendKey(SDLK_RETURN, 0);
    for (int i = 0; i < 20; i++) renderFrame(1.0f / 60.0f);
    assert(opcoesAberta());
    assert(opcoes.p5.destino.h <= 720.0f - 60.0f);
    while (opcoes.ultimoItens[opcoes.foco] != OP_MAIS) sendKey(SDLK_DOWN, 0);
    assert(opcoes.scrollAlvo > 0.0f);
    for (int i = 0; i < 15; i++) renderFrame(1.0f / 60.0f);
    assert(opcoes.scroll > 0.0f);
    opcoesFecharAgora();
    gfx_escala_ui_definir(1.0f);
  }

  // 8. #56 keyboard shortcuts (Space play/pause, 0 aspect, m mark scene)
  {
    player_shot_estado(mockNow, 1122.0f, 3430.0f, 1, PLR_PLAY, 0, 0);
    video_buscar(1122.0);
    int prevToc = tocando;
    sendKey(SDLK_SPACE, 0);
    assert(tocando != prevToc);
    int prevAsp = aspecto;
    sendKey(SDLK_0, 0);
    assert(aspecto != prevAsp);
    pedMarcarCena = 0;
    sendKey(SDLK_m, 0);
    assert(pedMarcarCena == 1);
  }

  player_shot_video(0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  // As threads de decodificação usam as condições da SDL até tex_encerrar().
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  IMG_Quit();
  SDL_Quit();

  puts("f11_lote1_core: PASS");
  return 0;
}
