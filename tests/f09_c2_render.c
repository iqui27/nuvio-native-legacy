#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "atualizacao.h"
#include "ctxmenu.h"
#include "diarioui.h"
#include "diarionuvem.h"
#include "gpunivel.h"
#include "home.h"
#include "idiomacod.h"
#include "ilha.h"
#include "modal21.h"
#include "nvtmp.h"
#include "perfilsel.h"
#include "perfis.h"
#include "plrui.h"
#include "teclado.h"
#include "tex_cache.h"
#include "farolgostoui.h"
#include "farol.h"
#include "farolsinal.h"
#include "farolficha.h"
#include "farolgosto.h"
#include "modal21_topo.h"
#include "ponteiro.h"
#include "sync.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080
#include "f09_render_fundos.h"

static Uint32 gAgora = 1000u;

static Uint32 tick(Uint32 dtMs) {
  gAgora += dtMs;
  return gAgora;
}

static Uint32 p01RelogioMs(void) {
  return gAgora;
}

static SDL_Event mkKey(Uint32 tipo, SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.state = (tipo == SDL_KEYDOWN) ? SDL_PRESSED : SDL_RELEASED;
  e.key.keysym.sym = sym;
  return e;
}

static void px(int x, int y, unsigned char *rgb) {
  unsigned char rgba[4] = { 0, 0, 0, 0 };
  glFinish();
  glReadPixels(x, H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  assert(glGetError() == GL_NO_ERROR);
  rgb[0] = rgba[0]; rgb[1] = rgba[1]; rgb[2] = rgba[2];
}

static void salvarPng(const char *dir, const char *nome) {
  static unsigned char p[W * H * 4], f[W * H * 4];
  char path[1024];
  SDL_Surface *s;
  if (!dir || !dir[0]) return;
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < H; y++) memcpy(f + y * W * 4, p + (H - 1 - y) * W * 4, W * 4);
  s = SDL_CreateRGBSurfaceWithFormatFrom(f, W, H, 32, W * 4, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  snprintf(path, sizeof path, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  printf("PNG %s\n", path);
}

static void quadroIni(void) {
  SDL_PumpEvents();
  ponteiro_quadro(gAgora);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  glClearColor(0.055f, 0.058f, 0.070f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

static void desenharIlhaPadrao(GLuint t0, GLuint t1, GLuint t2) {
  (void)t0; (void)t1; (void)t2;
  ilha_desenhar(gAgora);
}

static void seedPerfisRender(void) {
  const char *nomes[2] = { "Ana", "Henrique" };
  int pins[2] = { 1, 0 };
  setenv("NUVIO_AJ_QUADROS", "1", 1);
  perfis_teste_definir(nomes, pins, 2, 1);
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 0);
}

/* O gancho histórico f01_f02 aciona o seletor G-03/G-06.
 * Estas capturas não cobrem a folha lateral F01/F02 do Fluxo 09. */
static void testarPinSeletor(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  seedPerfisRender();
  perfilsel_iniciar();
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;
  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    char nome[64];

    /* F01: PIN normal com foco na tecla 5 */
    if (vidro == 0) {
      for (int w = 0; w < 16; w++) {
        tick(20);
        quadroIni();
        desenhaFundoRico(t0, t1, t2, 0.9f);
        perfilsel_teste_f01_f02("Ana", 2, 0, 0, 4);
        perfilsel_desenhar(gAgora);
        SDL_Delay(15);
      }
    }
    for (int f = 0; f < 4; f++) {
      tick(20);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      perfilsel_teste_f01_f02("Ana", 2, 0, 0, 4);
      perfilsel_desenhar(gAgora);
    }
    unsigned char pap[3], ink[3], above5[3], above4[3];
    px(930, 575, pap);   /* PIN do Fluxo 00: a tecla 5 em 960x598 */
    assert(pap[0] > 235 && pap[1] > 235 && pap[2] > 235);
    ink[0] = ink[1] = ink[2] = 255;
    for (int gy = 583; gy <= 613; gy++) {
      for (int gx = 949; gx <= 971; gx++) {
        unsigned char c[3];
        px(gx, gy, c);
        if ((int)c[0] + c[1] + c[2] < (int)ink[0] + ink[1] + ink[2]) memcpy(ink, c, 3);
      }
    }
    assert(ink[0] < 90 && ink[1] < 90 && ink[2] < 90);
    px(960, 552, above5);
    px(846, 552, above4);
    assert(abs((int)above5[0] - (int)above4[0]) <= 12);
    snprintf(nome, sizeof nome, "c2_seletor_pin_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);

    /* F02: PIN errado com tentativas > 0 */
    for (int f = 0; f < 4; f++) {
      tick(20);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      perfilsel_teste_f01_f02("Ana", 4, 1, 2, 4);
      perfilsel_desenhar(gAgora);
    }
    px(930, 575, pap);   /* PIN do Fluxo 00: a tecla 5 em 960x598 */
    assert(pap[0] > 235 && pap[1] > 235 && pap[2] > 235);
    snprintf(nome, sizeof nome, "c2_seletor_pin_erro_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);
  }
  perfilsel_iniciar();
  seedPerfisRender();
  printf("PIN do seletor e erro render OK\n");
}

static int contarP6Fio(void) {
  int hits = 0;
  for (int y = 140; y <= 290; y++) {
    for (int x = 1380; x <= 1780; x += 4) {
      unsigned char c[3];
      px(x, y, c);
      if (c[0] > 205 && c[1] > 205 && c[2] > 205) hits++;
    }
  }
  return hits;
}

static void testarContinuarF06F07(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "tt3659388");
  snprintf(ci.tipo, sizeof ci.tipo, "movie");
  snprintf(ci.titulo, sizeof ci.titulo, "The Martian");
  ci.restanteMin = 86;

  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;

  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    char nome[64];

    ctx_abrir_sessao();
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", 0);
    assert(ctx_f06_ativo() == 1 && ctx_f06_foco() == 0 && ctx_f06_p6_armado() == 0);
    for (int f = 0; f < 6; f++) {
      tick(20);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      ctx_atualizar(0.02f, gAgora);
      ctx_desenhar(gAgora);
    }
    unsigned char veil[3], card[3];
    px(220, 120, veil);
    px(1260, 60, card);
    assert((int)card[0] + card[1] + card[2] != (int)veil[0] + veil[1] + veil[2]);
    snprintf(nome, sizeof nome, "f06_continuar_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);

    ctx_abrir_sessao();
    ctx_f06_abrir_teste(&ci, "Filme · 1 h 26 min restantes", 1);
    assert(ctx_f06_ativo() == 1 && ctx_f06_foco() == 1 && ctx_f06_p6_armado() == 1);
    for (int f = 0; f < 6; f++) {
      tick(20);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      ctx_atualizar(0.02f, gAgora);
      ctx_desenhar(gAgora);
    }
    int fios = contarP6Fio();
    assert(fios > 20);
    snprintf(nome, sizeof nome, "f07_continuar_p6_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);
  }
  ctx_abrir_sessao();
  printf("F06 + F07 P6 render OK\n");
}

static int contarBarraBranca(void) {
  int br = 0;
  for (int y = 230; y <= 335; y++) {   /* acima do botao "Ocultar" */
    int row = 0;
    for (int x = 1280; x <= 1480; x += 2) {
      unsigned char c[3];
      px(x, y, c);
      if (c[0] > 215 && c[1] > 215 && c[2] > 215) row++;
    }
    if (row > 55) br++;
  }
  return br;
}

static void testarAtualizacaoF03(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  static const char *notas =
    "• A reprodução não trava mais em TVs LG\n"
    "• A Home abre mais rápido\n"
    "• Legendas mantêm o tamanho após avançar\n";
  struct { const char *id; int est; float pct; const char *passo; int enc; int expFoco; } cs[5] = {
    { "u1", 0, -1.0f, "", 0, 0 },
    { "u2", 2, 42.0f, "Downloading", 0, -1 },
    { "u3", 2, 78.0f, "Verificando", 0, -1 },
    { "u4", 3, 100.0f, "", 1, 0 },
    { "u5", 4, 0.0f, "Verificando", 0, 0 },
  };
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;

  /* Regra U2: pct < 0 omite barra de progresso vs pct = 42.0f */
  valor[AJ_VIDRO] = 0;
  atualizacao_teste_f03(2, -1.0f, "Downloading", "2.1.4", notas, 0, 1);
  for (int f = 0; f < 10; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    atualizacao_atualizar(0.025f, gAgora);
    atualizacao_desenhar(gAgora);
  }
  int semBarra = contarBarraBranca();
  atualizacao_teste_f03(2, 42.0f, "Downloading", "2.1.4", notas, 0, 1);
  for (int f = 0; f < 10; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    atualizacao_atualizar(0.025f, gAgora);
    atualizacao_desenhar(gAgora);
  }
  int comBarra = contarBarraBranca();
  assert(comBarra >= semBarra + 3);

  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    for (int i = 0; i < 5; i++) {
      char nome[64];
      atualizacao_teste_f03(cs[i].est, cs[i].pct, cs[i].passo, "2.1.4", notas, cs[i].enc, 1);
      if (cs[i].expFoco >= 0) assert(atualizacao_teste_foco() == cs[i].expFoco);
      for (int f = 0; f < 12; f++) {
        tick(25);
        quadroIni();
        desenhaFundoRico(t0, t1, t2, 0.9f);
        atualizacao_atualizar(0.025f, gAgora);
        atualizacao_desenhar(gAgora);
        if (f < 4) SDL_Delay(15);
      }
      snprintf(nome, sizeof nome, "f03_%s_%s", cs[i].id, suf);
      salvarPng(dir, nome);
      SDL_GL_SwapWindow(win);
    }
  }
  SDL_Event esc = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
  atualizacao_evento(&esc);
  printf("F03 U1..U5 render OK (comBarra=%d semBarra=%d)\n", comBarra, semBarra);
}

static void testarG01eB3(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  (void)t0; (void)t1; (void)t2;
  valor[AJ_ANIM] = 0;
  valor[AJ_TEMA] = 0;
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    char nome[64];
    home_sair_modal_abrir();
    assert(home_sair_modal_aberto() == 1 && home_sair_modal_foco() == 0);
    for (int f = 0; f < 30; f++) {
      tick(25);
      quadroIni();
      home_atualizar(0.025f, gAgora);
      home_desenhar(gAgora);
      home_sair_modal_desenhar(gAgora);
    }
    int whiteBtn = 0;
    for (int y = 550; y <= 630; y += 2) {
      for (int x = 560; x <= 760; x += 2) {
        unsigned char c[3];
        px(x, y, c);
        if (c[0] > 235 && c[1] > 235 && c[2] > 235) whiteBtn++;
      }
    }
    assert(whiteBtn > 100);
    snprintf(nome, sizeof nome, "g01_sair_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);
    home_sair_modal_fechar();
    for (int f = 0; f < 16; f++) {
      tick(25);
      home_atualizar(0.025f, gAgora);
    }
  }

  /* B3 Depois (EN complete i18n) */
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  valor[AJ_VIDRO] = 0;
  assert(strcmp(i18n("Sair do Nuvio?"), "Sair do Nuvio?") != 0);
  home_sair_modal_abrir();
  assert(home_sair_modal_foco() == 0);
  for (int f = 0; f < 30; f++) {
    tick(25);
    quadroIni();
    home_atualizar(0.025f, gAgora);
    home_desenhar(gAgora);
    home_sair_modal_desenhar(gAgora);
  }
  salvarPng(dir, "c2_b3_depois_en");
  SDL_GL_SwapWindow(win);
  home_sair_modal_fechar();
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  printf("G01 + B3 render OK\n");
}

static void abrirModalIlha(GLuint t0, GLuint t1, GLuint t2, int espFoco) {
  /* Em TV o aviso aguarda o OK completo na cápsula. Fora da TV,
   * ex->abrir mantém a abertura automática. */
  if (layout_tv_ativo()) {
    Uint32 agora = SDL_GetTicks();
    if (agora > gAgora) gAgora = agora;
    for (int f = 0; f < 30 && !ilha_ok_aviso(); f++) {
      tick(25);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      desenharIlhaPadrao(t0, t1, t2);
    }
    assert(!ilha_modal_aberto() && ilha_ok_aviso());
    ilha_ok_armar();
    assert(!ilha_modal_aberto());
    int acao = ilha_ok_soltar();
    assert(acao == ILHA_OK_CONSUMIDO);
  }
  // A mola da superfície ainda excede o destino aos 750 ms. Capture em repouso.
  for (int f = 0; f < 72; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    desenharIlhaPadrao(t0, t1, t2);
  }
  assert(ilha_modal_aberto() == 1);
  assert(ilha_modal_teste_foco() == espFoco);
}

static void testarG07(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  const char *chave = "diario-cofre-desligar";
  int tema = valor[AJ_TEMA];
  valor[AJ_TEMA] = AJ_TEMA_RESERVA;
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    ilha_modal_fechar(1);
    ilha_retirar(chave);
    ilha_relogio_visivel(1);
    ilha_coberta(0);
    diarionuvem_pedir_desligar();
    abrirModalIlha(t0, t1, t2, 0);
    if (layout_tv_ativo()) {
      // G07 no meio da tela, folha de 640 x 303: Manter ocupa y=604..664.
      unsigned char dentro[3], fora[3];
      px(700, 616, dentro);
      px(700, 680, fora);
      assert(dentro[0] + dentro[1] + dentro[2] > fora[0] + fora[1] + fora[2] + 150);
    }
    salvarPng(dir, vidro == 0 ? "g07_diario_glass" : "g07_diario_solido");
    SDL_GL_SwapWindow(win);

    // Apenas observar o pedido da Ilha. A execução fica no teste isolado do Diário.
    SDL_Event ok = mkKey(SDL_KEYDOWN, SDLK_RETURN);
    char pedido[64];
    assert(ilha_evento(&ok));
    if (layout_tv_ativo()) {
      assert(ilha_modal_aberto() && !ilha_aviso_pediu(NULL, 0));
      ok.key.repeat = 1;
      assert(ilha_evento(&ok) && !ilha_aviso_pediu(NULL, 0));
      ok = mkKey(SDL_KEYUP, SDLK_RETURN);
      assert(ilha_evento(&ok));
    }
    assert(!ilha_modal_aberto());
    assert(ilha_aviso_pediu(pedido, sizeof pedido) == 1 && !strcmp(pedido, chave));
    assert(!ilha_aviso_pediu(NULL, 0));
    ilha_modal_fechar(1);
    ilha_retirar(chave);

    // Trocar de botão com OK pressionado não autoriza apagar. Voltar também não.
    if (layout_tv_ativo()) {
      diarionuvem_pedir_desligar();
      abrirModalIlha(t0, t1, t2, 0);
      SDL_Event pressionar = mkKey(SDL_KEYDOWN, SDLK_RETURN);
      SDL_Event direita = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
      SDL_Event soltar = mkKey(SDL_KEYUP, SDLK_RETURN);
      SDL_Event voltar = mkKey(SDL_KEYDOWN, SDLK_ESCAPE);
      assert(ilha_evento(&pressionar) && ilha_evento(&direita));
      assert(ilha_modal_teste_foco() == 1);
      assert(ilha_evento(&soltar) && ilha_modal_aberto() && !ilha_aviso_pediu(NULL, 0));
      assert(ilha_evento(&voltar) && !ilha_modal_aberto() && !ilha_aviso_pediu(NULL, 0));
      ilha_modal_fechar(1);
      ilha_retirar(chave);
    }
  }
  valor[AJ_TEMA] = tema;
  printf("G07 Diário render OK\n");
}

static void rodarIlhaCaso(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2,
                          IlhaAvisoEx *ex, const IlhaModal *m, int espFoco,
                          const char *prefix, const char *dir) {
  static IlhaModal mCopy;
  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    char nome[64];

    ilha_modal_fechar(1);
    ilha_retirar(ex->chave);
    ilha_relogio_visivel(1);
    ilha_coberta(0);
    mCopy = *m;
    ex->modal = &mCopy;
    ilha_avisar_ex(ex);

    abrirModalIlha(t0, t1, t2, espFoco);
    if (vidro == 1) {
      /* P1-5: Sólido 100% opaco nao vaza a fenda vertical escura em x=1250..1280. Na folha
         presa ao relogio, a faixa livre e a margem de baixo. */
      float fx, fy, fw, fh;
      assert(ilha_rect(&fx, &fy, &fw, &fh) && fx < 1250.f && fw > 600.f);
      int py = (int)(fy + fh) - 9;
      unsigned char seam[3], adj[3];
      px(1265, py, seam);
      px(1320, py, adj);
      assert(abs((int)seam[0] - (int)adj[0]) <= 2 &&
             abs((int)seam[1] - (int)adj[1]) <= 2 &&
             abs((int)seam[2] - (int)adj[2]) <= 2);
    }
    snprintf(nome, sizeof nome, "%s_%s", prefix, suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);
    ilha_modal_fechar(1);
    ilha_retirar(ex->chave);
  }
}

static void testarIlhaG09I04I07(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  IlhaModal m;
  IlhaAvisoEx ex;
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;

  /* G09 AV_CRASH (2 acoes) */
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", "Aviso");
  snprintf(m.titulo, sizeof m.titulo, "%s", "O Nuvio fechou de repente");
  snprintf(m.texto, sizeof m.texto, "%s", "Enviar o registro ajuda a encontrar a causa. Ele some sozinho em 30 dias.");
  m.cabecalho = 1; m.nBotoes = 2; m.focoInicial = 0;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", "Agora não");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", "Enviar registro");
  memset(&ex, 0, sizeof ex);
  ex.chave = "av:crash:1"; ex.tipo = ILHA_ERRO; ex.texto = m.titulo; ex.ms = 10000u; ex.abrir = 1;
  rodarIlhaCaso(win, t0, t1, t2, &ex, &m, 0, "g09_crash", dir);

  /* I04 Enquete (foco inicial Agora nao = 1) */
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", "Enquete");
  snprintf(m.titulo, sizeof m.titulo, "%s", "Como está a fluidez da Home?");
  snprintf(m.texto, sizeof m.texto, "%s", "Leva poucos segundos.");
  m.cabecalho = 1; m.nBotoes = 3; m.focoInicial = 1;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", "Responder");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", "Agora não");
  snprintf(m.botao[2], sizeof m.botao[2], "%s", "Sem enquetes");
  memset(&ex, 0, sizeof ex);
  ex.chave = "enquete:v1"; ex.tipo = ILHA_ACENTO; ex.texto = m.kicker; ex.ms = 10000u; ex.abrir = 1;
  rodarIlhaCaso(win, t0, t1, t2, &ex, &m, 1, "i04_enquete", dir);

  /* I07 Juntos ("De Sam", foco inicial Agora nao = 0, a esquerda) */
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", "Juntos");
  snprintf(m.titulo, sizeof m.titulo, "%s", "Assistir Arrival juntos?");
  snprintf(m.texto, sizeof m.texto, "%s", "Cada pessoa assiste na própria conta. Se sua fonte for outra versão, o Nuvio avisa.");
  snprintf(m.rostoNome, sizeof m.rostoNome, "%s", "Sam");
  m.nBotoes = 2; m.focoInicial = 0;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", "Agora não");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", "Entrar");
  memset(&ex, 0, sizeof ex);
  ex.chave = "juntos:c:1"; ex.tipo = ILHA_ACENTO; ex.texto = "Convite"; ex.rostoNome = "Sam"; ex.ms = 10000u; ex.abrir = 1;
  rodarIlhaCaso(win, t0, t1, t2, &ex, &m, 0, "i07_juntos", dir);

  printf("G09 + I04 + I07 render OK\n");
}

/* I09 (JbHzy): a Pergunta da chave da API, com os renderers de ajustes.c. */
static void testarI09(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;
  byokEditorProv = SENSE_BYOK_GEMINI;
  byokEditorFoco = 0;
  byokEditorQrAtivo = 0;
  byokEditorMsg[0] = 0;
  byokEditorAberto = 1;
  for (int vidro = 1; vidro >= 0; vidro--) {
    valor[AJ_VIDRO] = vidro == 0;
    for (int f = 0; f < 8; f++) {
      tick(25);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      byokEditorDesenhar();
      if (f < 7) SDL_GL_SwapWindow(win);
    }
    salvarPng(dir, vidro ? "i09_chave_glass" : "i09_chave_solido");
    SDL_GL_SwapWindow(win);
  }
  byokEditorAberto = 0;
}

static void testarB7KeyPin(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  static unsigned char bufCom[W * H * 4], bufSem[W * H * 4];
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  valor[AJ_VIDRO] = 0;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;

  /* Passagem 1: controle COM contador visivel */
  teclado_esquecer();
  teclado_abrir_com("Chave do Gemini", FT_SENSE_BYOK_SO_NESTA_TV, SENSE_BYOK_CHAVE_MAX, PST_ALFA_CHAVE, NULL);
  teclado_ocultar_contador(0);
  teclado_segredo(0);
  assert(teclado_contador_visivel() == 1);
  for (int f = 0; f < 30; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    teclado_atualizar(0.025f, gAgora);
    teclado_desenhar(gAgora);
  }
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, bufCom);

  /* Passagem 2: B7 real SEM contador */
  teclado_esquecer();
  teclado_abrir_com("Chave do Gemini", FT_SENSE_BYOK_SO_NESTA_TV, SENSE_BYOK_CHAVE_MAX, PST_ALFA_CHAVE, NULL);
  teclado_segredo(1);
  teclado_ocultar_contador(1);
  assert(teclado_contador_visivel() == 0);
  for (int f = 0; f < 30; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    teclado_atualizar(0.025f, gAgora);
    teclado_desenhar(gAgora);
  }
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, bufSem);

  int diffPixels = 0;
  for (int y = 260; y <= 760; y++) {
    int glY = H - 1 - y;
    for (int x = 380; x <= 760; x++) {
      size_t idx = ((size_t)glY * W + (size_t)x) * 4u;
      int d = abs((int)bufCom[idx] - (int)bufSem[idx]);
      if (d > 22) diffPixels++;
    }
  }
  assert(diffPixels >= 20);
  salvarPng(dir, "c2_b7_depois_key_pin");
  SDL_GL_SwapWindow(win);
  teclado_esquecer();
  printf("B7 Key/PIN render OK (counter diffPixels=%d)\n", diffPixels);
}

static void testarB14DiarySync(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir, int vidro) {
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  valor[AJ_VIDRO] = vidro;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;

  diarioui_fechar();
  diarioui_abrir();
  SDL_Event up = mkKey(SDL_KEYDOWN, SDLK_UP);
  SDL_Event right = mkKey(SDL_KEYDOWN, SDLK_RIGHT);
  SDL_Event ok = mkKey(SDL_KEYDOWN, SDLK_RETURN);
  diarioui_evento(&up);
  diarioui_evento(&up);
  diarioui_evento(&right);
  diarioui_evento(&ok);
  assert(diarioui_teste_sync_disponivel() == 0);
  assert(diarioui_cobre_ilha() == 1);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));

  for (int f = 0; f < 35; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    diarioui_atualizar(0.025f, gAgora);
    diarioui_desenhar(gAgora);
  }

  // Geometria da folha D-10/D-13 do #1303 (desenharFolhaOverlay em diarioui.c).
  const float fw = MODAL21_FOLHA_LISTA_W, fh = 466.0f;
  const float fx = (NV_TELA_W - fw) * 0.5f, fy = 190.0f;
  const float bx0 = fx + MODAL21_FOLHA_MARGEM;
  const float by = fy + fh - MODAL21_FOLHA_MARGEM - MODAL21_BOTAO_H;
  const float bw0 = modal21_botao_largura("Entrar", "aj_log-in");
  const float bw1 = modal21_botao_largura("Sincronizar agora", "aj_refresh-cw");
  int xEntrar = (int)(bx0 + bw0 * 0.5f);
  int xSync = (int)(bx0 + bw0 + MODAL21_BOTAO_GAP + bw1 * 0.5f);
  int yBtn = (int)(by + 12.0f);

  unsigned char entrarBg[3], syncBg[3];
  px(xEntrar, yBtn, entrarBg);
  px(xSync, yBtn, syncBg);
  assert((int)entrarBg[0] + entrarBg[1] + entrarBg[2] >
         (int)syncBg[0] + syncBg[1] + syncBg[2] + 150);

  salvarPng(dir, vidro == 0 ? "c2_b14_depois_diary_sync" : "c2_b14_depois_diary_sync_solido");
  SDL_GL_SwapWindow(win);
  diarioui_fechar();
  printf("B14 Diary Sync render OK\n");
}

int main(void) {
  char dir[1024];
  const char *outDir = getenv("F09_C2_STAGE");
  snprintf(dir, sizeof dir, "%s/f09-c2-render-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  farolsinal_pasta(dir);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

  SDL_Window *win = SDL_CreateWindow("f09_c2_render", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  gpun_definir_nivel(0);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();
  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;
  seedPerfisRender();
  home_iniciar("deploy/app/art");

  GLuint t0 = 0, t1 = 0, t2 = 0;
  f09_carregar_fundos(&t0, &t1, &t2);

  testarPinSeletor(win, t0, t1, t2, outDir);
  testarContinuarF06F07(win, t0, t1, t2, outDir);
  testarAtualizacaoF03(win, t0, t1, t2, outDir);
  testarG01eB3(win, t0, t1, t2, outDir);
  testarIlhaG09I04I07(win, t0, t1, t2, outDir);
  testarG07(win, t0, t1, t2, outDir);
  testarI09(win, t0, t1, t2, outDir);
  testarB7KeyPin(win, t0, t1, t2, outDir);
  for (int vidro = 0; vidro <= 1; vidro++)
    testarB14DiarySync(win, t0, t1, t2, outDir, vidro);

  /* G02 + G12 + P0-1 (ponteiro hover nao zera gosto; clique/OK zera; camada isolada) */
  {
    valor[AJ_IDIOMA] = IDIOMA_PT + 1;
    valor[AJ_TEMA] = 0;
    valor[AJ_ANIM] = 0;
    GfxRect errBox = modal21_p5_destino_pergunta(285.0f);
    for (int vidro = 0; vidro <= 1; vidro++) {
      valor[AJ_VIDRO] = vidro;
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, W, H }, errBox, (float)NV_R_ISLAND_MODAL, 1.0f);
      modal21_desenhar_erro(errBox, "Não foi possível carregar", "Mensagem longa para validar a quebra de linha.", 0, 1.0f);
      unsigned char c[3];
      px((int)(errBox.x + errBox.w * 0.5f), (int)(errBox.y + 12.0f), c);
      assert(c[0] + c[1] + c[2] > 0);
      salvarPng(outDir, vidro == 0 ? "g02_erro_glass" : "g02_erro_solido");
      SDL_GL_SwapWindow(win);

      farolgostoui_abrir_zerar();
      for (int f = 0; f < 30; f++) {
        tick(25);
        quadroIni();
        desenhaFundoRico(t0, t1, t2, 0.9f);
        farolgostoui_atualizar(0.025f, gAgora);
        farolgostoui_desenhar(gAgora);
      }
      assert(farolgostoui_modo() == 2 && farolgostoui_foco() == 1);
      salvarPng(outDir, vidro == 0 ? "g12_redefinir_glass" : "g12_redefinir_solido");
      SDL_GL_SwapWindow(win);
      farolgostoui_fechar();
    }

    farolsinal_iniciar();
    farol_recomendar_definir(1, NULL);
    CatItem ciGosto;
    memset(&ciGosto, 0, sizeof ciGosto);
    snprintf(ciGosto.imdb, sizeof ciGosto.imdb, "tt0000101");
    snprintf(ciGosto.titulo, sizeof ciGosto.titulo, "Filme Um");
    snprintf(ciGosto.tipo, sizeof ciGosto.tipo, "movie");
    snprintf(ciGosto.genero, sizeof ciGosto.genero, "Drama");
    ciGosto.tmdb = 70001;
    FarolFicha fichaGosto;
    assert(farolficha_ler_item(&ciGosto, &fichaGosto));
    farolsinal_ficha_ok(farolficha_chave(&fichaGosto), &fichaGosto);
    farolsinal_mais_assim(&ciGosto);
    for (int w = 0; w < 200 && farolsinal_teste_trabalho(); w++) SDL_Delay(5);

    char tops[4][64];
    int nTopAntes = farol_gosto_top(FG_DIM_GENERO, tops, 4);
    assert(nTopAntes > 0);

    ponteiro_iniciar();
    ponteiro_teste_relogio(p01RelogioMs);
    ponteiro_teste_janela(W, H);
    ponteiro_teste_toque(0);
    {
      SDL_Event acorda = {0};
      acorda.type = SDL_MOUSEMOTION;
      acorda.motion.x = W / 2;
      acorda.motion.y = H / 2;
      ponteiro_evento(&acorda, farolgostoui_evento);
    }
    assert(ponteiro_ativo());
    farolgostoui_abrir_zerar();
    assert(farolgostoui_aberto() && farolgostoui_modo() == 2 && farolgostoui_foco() == 1);
    for (int f = 0; f < 30; f++) {
      tick(25);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      ponteiro_alvo(10.0f, 10.0f, 80.0f, 80.0f, NULL, NULL, 99, 0);
      farolgostoui_atualizar(0.025f, gAgora);
      farolgostoui_desenhar(gAgora);
      ponteiro_desenhar();
    }
    const PonteiroAlvo *alvos = NULL;
    int nAlvos = ponteiro_teste_lista(&alvos);
    int a0 = -1, a1 = -1, vazouFundo = 0;
    for (int i = 0; i < nAlvos; i++) {
      if (alvos[i].a == 99) vazouFundo = 1;
      if (alvos[i].focar && alvos[i].a == 0) a0 = i;
      if (alvos[i].focar && alvos[i].a == 1) a1 = i;
    }
    assert(!vazouFundo);
    assert(a0 >= 0 && a1 >= 0);

    SDL_Event mv0 = {0}, mv1 = {0}, dn = {0}, up = {0};
    mv0.type = SDL_MOUSEMOTION;
    mv0.motion.x = (Sint32)(alvos[a0].x + alvos[a0].w * 0.5f);
    mv0.motion.y = (Sint32)(alvos[a0].y + alvos[a0].h * 0.5f);
    ponteiro_evento(&mv0, farolgostoui_evento);
    assert(farolgostoui_foco() == 0);
    assert(farolgostoui_aberto() == 1);
    assert(farol_gosto_top(FG_DIM_GENERO, tops, 4) == nTopAntes);

    mv1.type = SDL_MOUSEMOTION;
    mv1.motion.x = (Sint32)(alvos[a1].x + alvos[a1].w * 0.5f);
    mv1.motion.y = (Sint32)(alvos[a1].y + alvos[a1].h * 0.5f);
    ponteiro_evento(&mv1, farolgostoui_evento);
    assert(farolgostoui_foco() == 1);
    assert(farolgostoui_aberto() == 1);
    assert(farol_gosto_top(FG_DIM_GENERO, tops, 4) == nTopAntes);

    ponteiro_evento(&mv0, farolgostoui_evento);
    dn.type = SDL_MOUSEBUTTONDOWN; dn.button.button = SDL_BUTTON_LEFT; dn.button.x = mv0.motion.x; dn.button.y = mv0.motion.y;
    up.type = SDL_MOUSEBUTTONUP; up.button.button = SDL_BUTTON_LEFT; up.button.x = mv0.motion.x; up.button.y = mv0.motion.y;
    ponteiro_evento(&dn, farolgostoui_evento);
    ponteiro_evento(&up, farolgostoui_evento);
    for (int w = 0; w < 200 && farolsinal_teste_trabalho(); w++) SDL_Delay(5);
    assert(farolgostoui_modo() == 0);
    for (int f = 0; f < 30 && farolgostoui_aberto(); f++) {
      tick(25);
      farolgostoui_atualizar(0.025f, gAgora);
    }
    assert(!farolgostoui_aberto());
    assert(farol_gosto_top(FG_DIM_GENERO, tops, 4) == 0);

    snprintf(ciGosto.imdb, sizeof ciGosto.imdb, "tt0000102");
    farolsinal_mais_assim(&ciGosto);
    for (int w = 0; w < 200 && farolsinal_teste_trabalho(); w++) SDL_Delay(5);
    assert(farol_gosto_top(FG_DIM_GENERO, tops, 4) > 0);
    farolgostoui_abrir_zerar();
    assert(farolgostoui_aberto() && farolgostoui_foco() == 1);
    SDL_Event kRight = mkKey(SDL_KEYDOWN, SDLK_RIGHT);   // Fluxo 09 G12: [Cancelar][Zerar gosto]
    SDL_Event kOk = mkKey(SDL_KEYDOWN, SDLK_RETURN);
    farolgostoui_evento(&kRight);
    assert(farolgostoui_foco() == 0);
    farolgostoui_evento(&kOk);
    for (int w = 0; w < 200 && farolsinal_teste_trabalho(); w++) SDL_Delay(5);
    assert(farolgostoui_modo() == 0);
    for (int f = 0; f < 30 && farolgostoui_aberto(); f++) {
      tick(25);
      farolgostoui_atualizar(0.025f, gAgora);
    }
    assert(!farolgostoui_aberto());
    assert(farol_gosto_top(FG_DIM_GENERO, tops, 4) == 0);

    ponteiro_teste_relogio(NULL);
    printf("G02 + G12 + P0-1 render OK\n");
  }

  printf("f09_c2_render: tudo ok\n");
  return 0;
}
