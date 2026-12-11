#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "atualizacao.h"
#include "ctxmenu.h"
#include "diarioui.h"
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
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080

static Uint32 gAgora = 1000u;

static Uint32 tick(Uint32 dtMs) {
  gAgora += dtMs;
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

static void desenhaFundoRico(GLuint t0, GLuint t1, GLuint t2, float tint) {
  gfx_cor((GfxRect){ 0, 0, W, H }, 0.0f, 0.04f, 0.05f, 0.07f, 1.0f);
  if (t0) gfx_rect((GfxRect){ 60.0f, 60.0f, 580.0f, 960.0f }, t0, GFX_TEXTURA, 0, 0, 0, 0, tint, 0.85f, 0.90f, 1.0f);
  else gfx_cor((GfxRect){ 60.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.16f * tint, 0.34f, 0.56f, 1.0f);
  if (t1) gfx_rect((GfxRect){ 670.0f, 60.0f, 580.0f, 960.0f }, t1, GFX_TEXTURA, 0, 0, 0, 0, 0.95f, tint, 0.85f, 1.0f);
  else gfx_cor((GfxRect){ 670.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.45f, 0.22f * tint, 0.38f, 1.0f);
  if (t2) gfx_rect((GfxRect){ 1280.0f, 60.0f, 580.0f, 960.0f }, t2, GFX_TEXTURA, 0, 0, 0, 0, 0.85f, 0.90f, tint, 1.0f);
  else gfx_cor((GfxRect){ 1280.0f, 60.0f, 580.0f, 960.0f }, 0.03f, 0.20f, 0.48f, 0.40f * tint, 1.0f);
}

static void desenharIlhaPadrao(GLuint t0, GLuint t1, GLuint t2) {
  (void)t0; (void)t1; (void)t2;
  ilha_desenhar(gAgora);
}

static void testarPinF01F02(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  valor[AJ_TEMA] = 0;
  valor[AJ_ANIM] = 0;
  for (int vidro = 0; vidro <= 1; vidro++) {
    valor[AJ_VIDRO] = vidro;
    const char *suf = vidro == 0 ? "glass" : "solido";
    char nome[64];

    /* F01: PIN normal com foco na tecla 5 */
    for (int f = 0; f < 4; f++) {
      tick(20);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      perfilsel_teste_f01_f02("Ana", 2, 0, 0, 4);
      perfilsel_desenhar(gAgora);
    }
    unsigned char pap[3], ink[3], above5[3], above4[3];
    px(1516, 326, pap);
    assert(pap[0] > 235 && pap[1] > 235 && pap[2] > 235);
    ink[0] = ink[1] = ink[2] = 255;
    for (int gy = 340; gy <= 368; gy++) {
      for (int gx = 1542; gx <= 1564; gx++) {
        unsigned char c[3];
        px(gx, gy, c);
        if ((int)c[0] + c[1] + c[2] < (int)ink[0] + ink[1] + ink[2]) memcpy(ink, c, 3);
      }
    }
    assert(ink[0] < 90 && ink[1] < 90 && ink[2] < 90);
    px(1552, 309, above5);
    px(1442, 309, above4);
    assert(abs((int)above5[0] - (int)above4[0]) <= 12);
    snprintf(nome, sizeof nome, "f01_pin_%s", suf);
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
    px(1516, 326, pap);
    assert(pap[0] > 235 && pap[1] > 235 && pap[2] > 235);
    snprintf(nome, sizeof nome, "f02_pin_erro_%s", suf);
    salvarPng(dir, nome);
    SDL_GL_SwapWindow(win);
  }
  perfilsel_iniciar();
  printf("F01 + F02 render OK\n");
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
  for (int y = 230; y <= 360; y++) {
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
    { "u1", 0, -1.0f, "", 0, 1 },
    { "u2", 2, 42.0f, "Downloading", 0, -1 },
    { "u3", 2, 78.0f, "Verificando", 0, -1 },
    { "u4", 3, 100.0f, "", 1, 1 },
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
  }
  salvarPng(dir, "c2_b3_depois_en");
  SDL_GL_SwapWindow(win);
  home_sair_modal_fechar();
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  printf("G01 + B3 render OK\n");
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

    for (int f = 0; f < 30; f++) {
      tick(25);
      quadroIni();
      desenhaFundoRico(t0, t1, t2, 0.9f);
      desenharIlhaPadrao(t0, t1, t2);
    }
    assert(ilha_modal_aberto() == 1);
    assert(ilha_modal_teste_foco() == espFoco);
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
  snprintf(m.titulo, sizeof m.titulo, "%s", "O app fechou sozinho da última vez");
  snprintf(m.texto, sizeof m.texto, "%s", "Você pode enviar o último registro para ajudar a corrigir o problema.");
  m.nBotoes = 2; m.focoInicial = 0;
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
  m.nBotoes = 3; m.focoInicial = 1;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", "Responder");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", "Agora não");
  snprintf(m.botao[2], sizeof m.botao[2], "%s", "Não receber mais");
  memset(&ex, 0, sizeof ex);
  ex.chave = "enquete:v1"; ex.tipo = ILHA_ACENTO; ex.texto = m.kicker; ex.ms = 10000u; ex.abrir = 1;
  rodarIlhaCaso(win, t0, t1, t2, &ex, &m, 1, "i04_enquete", dir);

  /* I07 Juntos ("De Sam", foco inicial Agora nao = 1) */
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", "Juntos");
  snprintf(m.titulo, sizeof m.titulo, "%s", "The Martian");
  snprintf(m.texto, sizeof m.texto, "%s", "Quer assistir este episódio agora?");
  snprintf(m.rostoNome, sizeof m.rostoNome, "%s", "Sam");
  m.nBotoes = 2; m.focoInicial = 1;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", "Entrar");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", "Agora não");
  memset(&ex, 0, sizeof ex);
  ex.chave = "juntos:c:1"; ex.tipo = ILHA_ACENTO; ex.texto = "Convite"; ex.rostoNome = "Sam"; ex.ms = 10000u; ex.abrir = 1;
  rodarIlhaCaso(win, t0, t1, t2, &ex, &m, 1, "i07_juntos", dir);

  printf("G09 + I04 + I07 render OK\n");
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

static void testarB14DiarySync(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  valor[AJ_VIDRO] = 0;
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
  assert(diarioui_teste_sync_foco() == 1);

  for (int f = 0; f < 35; f++) {
    tick(25);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 0.9f);
    diarioui_atualizar(0.025f, gAgora);
    diarioui_desenhar(gAgora);
  }

  const float bx0 = (NV_TELA_W - MODAL21_PERGUNTA_W) * 0.5f + 32.0f;
  const float by = (NV_TELA_H - 292.0f) * 0.5f + 292.0f - 32.0f - MODAL21_BOTAO_H;
  const float bw0 = modal21_botao_largura(i18n("Sincronizar agora"), NULL);
  const float bw1 = modal21_botao_largura(i18n("Fechar"), NULL);
  int xSync = (int)(bx0 + bw0 * 0.5f);
  int xClose = (int)(bx0 + bw0 + MODAL21_BOTAO_GAP + bw1 * 0.5f);
  int yBtn = (int)(by + 12.0f);

  unsigned char syncBg[3], closeBg[3];
  px(xSync, yBtn, syncBg);
  px(xClose, yBtn, closeBg);
  assert((int)closeBg[0] + closeBg[1] + closeBg[2] >
         (int)syncBg[0] + syncBg[1] + syncBg[2] + 150);

  salvarPng(dir, "c2_b14_depois_diary_sync");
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
  home_iniciar("deploy/app/art");

  GLuint t0 = 0, t1 = 0, t2 = 0;
  for (int i = 0; i < 30 && (!t0 || !t1 || !t2); i++) {
    tex_novo_quadro();
    tex_bombear(12);
    t0 = tex_obter("deploy/app/art/00.jpg");
    t1 = tex_obter("deploy/app/art/03.jpg");
    t2 = tex_obter("deploy/app/art/07.jpg");
    SDL_Delay(5);
  }

  testarPinF01F02(win, t0, t1, t2, outDir);
  testarContinuarF06F07(win, t0, t1, t2, outDir);
  testarAtualizacaoF03(win, t0, t1, t2, outDir);
  testarG01eB3(win, t0, t1, t2, outDir);
  testarIlhaG09I04I07(win, t0, t1, t2, outDir);
  testarB7KeyPin(win, t0, t1, t2, outDir);
  testarB14DiarySync(win, t0, t1, t2, outDir);

  printf("f09_c2_render: tudo ok\n");
  return 0;
}
