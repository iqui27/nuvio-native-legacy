#include <SDL2/SDL_image.h>
#include "../src/ajustes.c"
#include "modal21.h"
#include "perfilsel.h"
#include "perfis.h"
#include "plrui.h"
#include "tex_cache.h"
#include "gpunivel.h"
#include "nvtmp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define W 1920
#define H 1080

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
  ponteiro_quadro(1000u);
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

static void desenhaCapsulaRelogioMock(GfxRect orig, float a) {
  if (a <= 0.002f) return;
  gfx_material_tv(orig, 0.5f, GFX_MAT_CHROME, a);
  TxtLinha hora = txt_linha(TXT_PAPEL_LABEL, "21:42", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(hora, orig.x + 22.0f, orig.y + (orig.h - (float)hora.h) * 0.5f, a);
}

static void desenhaPerguntaCena(const Modal21P5 *m, Modal21P6 *p6, int focadoBotao,
                                Uint32 agora, GLuint t0, GLuint t1, GLuint t2,
                                const char *dir, const char *pngNome) {
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  if (!modal21_p5_capsula_oculta(m))
    desenhaCapsulaRelogioMock(modal21_p5_origem_padrao(), 1.0f);
  modal21_p5_desenhar_fundo(m, 1.0f);

  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(m);
  float dx = 0.0f, dy = 0.0f;
  modal21_p5_relogio_inset(m, &dx, &dy);
  float ac = m->alfaConteudo;
  if (m->curRect.w > 200.0f && m->formaA > 0.01f) {
    float horaAlpha = ac > 0.25f ? ac : m->formaA * 0.85f;
    TxtLinha hora = txt_linha(TXT_PAPEL_CAPTION, "21:42", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(hora, m->curRect.x + dx, m->curRect.y + dy,
                       horaAlpha * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
  if (ac > 0.002f) {
    GfxRect d = m->curRect;
    float pxX = d.x + 48.0f;
    TxtLinha kicker = txt_linha(TXT_PAPEL_LABEL_S, "ACOES DO TITULO", GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
    txt_desenhar_alpha(kicker, pxX + 64.0f, d.y + 44.0f, ac * GFX_TOK_A(NV_C_GLASS_FG_66));
    TxtLinha tit = txt_linha(TXT_PAPEL_TITLE, "Blade Runner 2049", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(tit, pxX, d.y + 92.0f, ac);
    TxtLinha sub = txt_linha(TXT_PAPEL_BODY, "Escolha uma acao rapida na fileira Continuar assistindo.",
                             GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
    txt_desenhar_alpha(sub, pxX, d.y + 140.0f, ac * GFX_TOK_A(NV_C_GLASS_FG_66));

    float by = d.y + 228.0f;
    float w0 = modal21_botao_largura("Reproduzir", "aj_play");
    float w1 = modal21_p6_largura("Remover da fileira", "Remover?");
    float w2 = modal21_botao_largura("Use QR code", NULL);
    modal21_botao((GfxRect){ pxX, by, w0, MODAL21_BOTAO_H },
                  "Reproduzir", "aj_play", focadoBotao == 0, MODAL21_BTN_NORMAL, ac);
    modal21_p6_desenhar(p6, (GfxRect){ pxX + w0 + MODAL21_BOTAO_GAP, by, w1, MODAL21_BOTAO_H },
                        "Remover da fileira", "Remover?", focadoBotao == 1, agora, ac);
    modal21_botao((GfxRect){ pxX + w0 + w1 + 2.0f * MODAL21_BOTAO_GAP, by, w2, MODAL21_BOTAO_H },
                  "Use QR code", NULL, focadoBotao == 2, MODAL21_BTN_NORMAL, ac);
  }
  modal21_p5_recorte_encerrar(rec);
  salvarPng(dir, pngNome);
}

static void testarB13(SDL_Window *win, const char *dir) {
  int temas[3] = { 0, 1, 7 };
  for (int i = 0; i < 3; i++) {
    unsigned char gBtn[3], sBtn[3], gPlr[3], sPlr[3];
    valor[AJ_TEMA] = temas[i];
    valor[AJ_ANIM] = 0;

    valor[AJ_VIDRO] = 0;
    quadroIni();
    modal21_botao((GfxRect){ 420.0f, 380.0f, 320.0f, MODAL21_BOTAO_H },
                  "Foco Botao", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
    plrui_pilula_foco((GfxRect){ 420.0f, 520.0f, 320.0f, MODAL21_BOTAO_H }, 1.0f);
    px(460, 408, gBtn);
    px(460, 548, gPlr);
    if (i == 1) salvarPng(dir, "c1_b13_focus_glass");
    SDL_GL_SwapWindow(win);

    valor[AJ_VIDRO] = 1;
    quadroIni();
    modal21_botao((GfxRect){ 420.0f, 380.0f, 320.0f, MODAL21_BOTAO_H },
                  "Foco Botao", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
    plrui_pilula_foco((GfxRect){ 420.0f, 520.0f, 320.0f, MODAL21_BOTAO_H }, 1.0f);
    px(460, 408, sBtn);
    px(460, 548, sPlr);
    if (i == 1) salvarPng(dir, "c1_b13_focus_solido");
    SDL_GL_SwapWindow(win);

    printf("B13 tema=%d vidroG=(%d,%d,%d) vidroS=(%d,%d,%d) plrG=(%d,%d,%d) plrS=(%d,%d,%d)\n", temas[i], gBtn[0], gBtn[1], gBtn[2], sBtn[0], sBtn[1], sBtn[2], gPlr[0], gPlr[1], gPlr[2], sPlr[0], sPlr[1], sPlr[2]); fflush(stdout);
    assert(gBtn[0] == sBtn[0] && gBtn[1] == sBtn[1] && gBtn[2] == sBtn[2]);
    assert(gPlr[0] == sPlr[0] && gPlr[1] == sPlr[1] && gPlr[2] == sPlr[2]);
  }
  printf("B13 OK: Glass == Solido focus RGB across 3 accents\n");
}

static void testarD25Comp1P6(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  valor[AJ_TEMA] = 1;
  valor[AJ_VIDRO] = 0;
  valor[AJ_ANIM] = 0;

  /* COMP-1 rest pill draws ZERO surface/capsule pixels outside label text */
  unsigned char bg[3], afterRest[3];
  quadroIni();
  gfx_cor((GfxRect){ 0, 0, W, H }, 0.0f, 0.14f, 0.18f, 0.24f, 1.0f);
  px(1015, 528, bg);
  float restW = modal21_botao((GfxRect){ 1000.0f, 500.0f, 0.0f, MODAL21_BOTAO_H },
                              "Use QR code", NULL, 0, MODAL21_BTN_NORMAL, 1.0f);
  px(1015, 528, afterRest);
  assert(abs((int)afterRest[0] - (int)bg[0]) <= 1 &&
         abs((int)afterRest[1] - (int)bg[1]) <= 1 &&
         abs((int)afterRest[2] - (int)bg[2]) <= 1);
  float focusW = modal21_botao((GfxRect){ 1000.0f, 600.0f, 0.0f, MODAL21_BOTAO_H },
                               "Use QR code", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
  assert(fabsf(restW - focusW) < 0.01f);
  SDL_GL_SwapWindow(win);

  GfxRect orig = modal21_p5_origem_padrao();
  GfxRect dest = modal21_p5_destino_pergunta(330.0f);
  Modal21P5 m;
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);
  for (int i = 0; i < 24; i++) modal21_p5_atualizar(&m, 0.016f);
  assert(m.estado == M21_ABERTO);

  Modal21P6 p6 = {0};
  modal21_p6_resetar(&p6);
  for (int w = 0; w < 12; w++) { desenhaPerguntaCena(&m, &p6, 0, 1000u, t0, t1, t2, NULL, NULL); SDL_GL_SwapWindow(win); SDL_Delay(4); }
  desenhaPerguntaCena(&m, &p6, 0, 1000u, t0, t1, t2, dir, "c1_p6_rest_glass");
  SDL_GL_SwapWindow(win);

  /* Arm Remover? and capture at 50% (1500 ms remaining) */
  SDL_Event okDown = {0};
  okDown.type = SDL_KEYDOWN;
  okDown.key.state = SDL_PRESSED;
  okDown.key.keysym.sym = SDLK_RETURN;
  modal21_p6_foco(&p6, 1);
  assert(modal21_p6_evento(&p6, &okDown, 1000u) == MODAL21_P6_ARMOU);
  desenhaPerguntaCena(&m, &p6, 1, 2500u, t0, t1, t2, dir, "c1_p6_armed_glass");
  {
    float pxX = dest.x + 48.0f;
    float w0 = modal21_botao_largura("Reproduzir", "aj_play");
    float w1 = modal21_p6_largura("Remover da fileira", "Remover?");
    float bx = pxX + w0 + MODAL21_BOTAO_GAP;
    int fioY = (int)roundf(dest.y + 228.0f + MODAL21_BOTAO_H - MODAL21_P6_FIO_MARGEM - 1.0f);
    unsigned char leftPx[3], rightPx[3];
    px((int)roundf(bx + MODAL21_P6_FIO_INSET + 12.0f), fioY, leftPx);
    px((int)roundf(bx + w1 - MODAL21_P6_FIO_INSET - 12.0f), fioY, rightPx);
    assert(memcmp(leftPx, rightPx, 3) != 0);
  }
  SDL_GL_SwapWindow(win);

  valor[AJ_VIDRO] = 1;
  desenhaPerguntaCena(&m, &p6, 1, 2500u, t0, t1, t2, dir, "c1_p6_armed_solido");
  SDL_GL_SwapWindow(win);

  valor[AJ_VIDRO] = 0;
  valor[AJ_ANIM] = 1;
  desenhaPerguntaCena(&m, &p6, 1, 2500u, t0, t1, t2, dir, "c1_p6_rm_glass");
  {
    float pxX = dest.x + 48.0f;
    float w0 = modal21_botao_largura("Reproduzir", "aj_play");
    float w1 = modal21_p6_largura("Remover da fileira", "Remover?");
    float bx = pxX + w0 + MODAL21_BOTAO_GAP;
    int fioY = (int)roundf(dest.y + 228.0f + MODAL21_BOTAO_H - MODAL21_P6_FIO_MARGEM - 1.0f);
    unsigned char leftPx[3], rightPx[3];
    px((int)roundf(bx + MODAL21_P6_FIO_INSET + 12.0f), fioY, leftPx);
    px((int)roundf(bx + w1 - MODAL21_P6_FIO_INSET - 12.0f), fioY, rightPx);
    assert(abs((int)leftPx[0] - (int)rightPx[0]) <= 3 &&
           abs((int)leftPx[1] - (int)rightPx[1]) <= 3 &&
           abs((int)leftPx[2] - (int)rightPx[2]) <= 3);
  }
  SDL_GL_SwapWindow(win);
  valor[AJ_ANIM] = 0;
  printf("D25/COMP-1/P6 render OK\n");
}

static void testarP5Blur(SDL_Window *win, GLuint t0, GLuint t1, GLuint t2, const char *dir) {
  valor[AJ_TEMA] = 1;
  valor[AJ_VIDRO] = 0;
  valor[AJ_ANIM] = 0;
  gfx_definir_efeitos_leves(0);
  gfx_modal_blur_invalidar();

  GfxRect orig = modal21_p5_origem_padrao();
  GfxRect dest = modal21_p5_destino_pergunta(340.0f);
  Modal21P5 m;
  Modal21P6 p6 = {0};
  modal21_p6_resetar(&p6);
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);

  /* Frame 1: mid-open (dt = 48 ms, cold blur capture + zero button bleed outside curRect) */
  modal21_p5_atualizar(&m, 0.048f);
  int belowX0 = (int)roundf(m.curRect.x + 88.0f);
  int belowX1 = (int)roundf(m.curRect.x + 150.0f);
  int belowY0 = (int)ceilf(m.curRect.y + m.curRect.h) + 8;
  int belowY1 = (int)ceilf(m.curRect.y + m.curRect.h) + 20;
  int belowY2 = (int)ceilf(m.curRect.y + m.curRect.h) + 34;
  int inBtnY = (int)roundf(m.curRect.y + 234.0f);
  unsigned char refBelow[4][3], refInBtn[3];
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  modal21_p5_desenhar_fundo(&m, 1.0f);
  px(belowX0, belowY0, refBelow[0]);
  px(belowX0, belowY1, refBelow[1]);
  px(belowX0, belowY2, refBelow[2]);
  px(belowX1, belowY1, refBelow[3]);
  px(belowX0, inBtnY, refInBtn);
  SDL_GL_SwapWindow(win);
  gfx_modal_blur_invalidar();

  desenhaPerguntaCena(&m, &p6, 0, 1000u, t0, t1, t2, dir, "c1_p5_open_50_glass");
  assert(gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
  assert(gfx_modal_blur_capturas == 1 && gfx_modal_blur_passadas == 2);
  {
    unsigned char gotBelow[4][3], gotInBtn[3];
    px(belowX0, belowY0, gotBelow[0]);
    px(belowX0, belowY1, gotBelow[1]);
    px(belowX0, belowY2, gotBelow[2]);
    px(belowX1, belowY1, gotBelow[3]);
    px(belowX0, inBtnY, gotInBtn);
    for (int k = 0; k < 4; k++) assert(memcmp(gotBelow[k], refBelow[k], 3) == 0);
    assert(memcmp(gotInBtn, refInBtn, 3) != 0);
  }
  SDL_GL_SwapWindow(win);

  /* Frames 2-4: hot morph frames -> 0 captures, 0 blur passes */
  for (int f = 0; f < 22; f++) {
    modal21_p5_atualizar(&m, 0.016f);
    quadroIni();
    desenhaFundoRico(t0, t1, t2, 1.0f);
    modal21_p5_desenhar_fundo(&m, 1.0f);
    assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    SDL_GL_SwapWindow(win);
  }
  assert(m.estado == M21_ABERTO);
  desenhaPerguntaCena(&m, &p6, 0, 1500u, t0, t1, t2, dir, "c1_p5_open_100_glass");
  assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
  {
    unsigned char blurPx[3];
    px((int)(dest.x + 80.0f), (int)(dest.y + 80.0f), blurPx);
    assert(blurPx[0] + blurPx[1] + blurPx[2] > 6);
  }
  SDL_GL_SwapWindow(win);

  /* Frame with changed backdrop -> triggers clean recapture (1 capture, 2 passes) */
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 0.65f);
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(gfx_modal_blur_capturas == 1 && gfx_modal_blur_passadas == 2);
  SDL_GL_SwapWindow(win);

  /* Solido mode -> 0 blur captures, 0 vidro passes, gfx_modal_blur_obter() == 0 */
  valor[AJ_VIDRO] = 1;
  desenhaPerguntaCena(&m, &p6, 0, 1600u, t0, t1, t2, dir, "c1_p5_open_100_solido");
  assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
  assert(gfx_vidro_capturas == 0 && gfx_vidro_passadas == 0);
  assert(gfx_modal_blur_obter() == 0);
  SDL_GL_SwapWindow(win);

  /* Light effects tier -> 0 modal blur passes AND 0 regional vidro passes from modal21 */
  valor[AJ_VIDRO] = 0;
  gfx_definir_efeitos_leves(1);
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  {
    int capAntes = gfx_vidro_capturas, pasAntes = gfx_vidro_passadas;
    modal21_p5_desenhar_fundo(&m, 1.0f);
    assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    assert(gfx_vidro_capturas == capAntes && gfx_vidro_passadas == pasAntes);
    assert(gfx_modal_blur_obter() == 0);
  }
  SDL_GL_SwapWindow(win);
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
  assert(gfx_vidro_capturas == 0 && gfx_vidro_passadas == 0);
  assert(gfx_modal_blur_obter() == 0);
  SDL_GL_SwapWindow(win);
  gfx_definir_efeitos_leves(0);

  /* Intra-frame invalidation of gfx_modal_blur_obter */
  quadroIni();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  gfx_modal_blur_invalidar();
  assert(gfx_modal_blur_obter() != 0);
  assert(gfx_modal_blur_capturas == 1 && gfx_modal_blur_passadas == 2);
  gfx_modal_blur_invalidar();
  assert(gfx_modal_blur_obter() != 0);
  assert(gfx_modal_blur_capturas == 2 && gfx_modal_blur_passadas == 4);
  SDL_GL_SwapWindow(win);

  /* Live video / punch-through safety: foscoBloq != 0 and vidroNFuros > 0 */
  gfx_modal_blur_invalidar();
  quadroIni();
  gfx_vidro_fosco_bloquear();
  desenhaFundoRico(t0, t1, t2, 1.0f);
  assert(gfx_modal_blur_obter() == 0);
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
  assert(gfx_vidro_capturas == 0 && gfx_vidro_passadas == 0);
  assert(gfx_vidro_com_fonte == 0 && gfx_vidro_chapados >= 1);
  SDL_GL_SwapWindow(win);

  {
    GLuint fboTex = 0, fbo = 0;
    glGenTextures(1, &fboTex);
    glBindTexture(GL_TEXTURE_2D, fboTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glBindTexture(GL_TEXTURE_2D, 0);
    gfx_tex_esquecer(0);

    quadroIni();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_furo(dest);
    assert(gfx_modal_blur_obter() == 0);
    assert(gfx_modal_blur_capturas == 0 && gfx_modal_blur_passadas == 0);
    GLuint ant = gfx_vidro_fonte_fixa(t0);
    gfx_material_tv(dest, NV_R_ISLAND / dest.h, GFX_MAT_MODAL, 1.0f);
    gfx_vidro_fonte_fixa(ant);
    assert(gfx_vidro_com_fonte == 0 && gfx_vidro_chapados >= 1);
    assert(gfx_vidro_capturas == 0 && gfx_vidro_passadas == 0);
    unsigned char rgba[4] = { 0, 0, 0, 0 };
    glFinish();
    glReadPixels((int)(dest.x + dest.w * 0.5f), H - 1 - (int)(dest.y + dest.h * 0.5f),
                 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    assert(glGetError() == GL_NO_ERROR);
    assert(rgba[3] > 89 && rgba[3] < 224);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &fboTex);
    gfx_tex_esquecer(0);
  }
  printf("P5 480x270 <=2-pass blur cache OK\n");
}

static void testarD31Pin(SDL_Window *win, const char *dir) {
  perfis_esquecer();
  dados_iniciar(NULL);
  assert(dados_gravar("perfis.txt", "1\t1\t1\t0\t#E91E63\tHenrique\t\tdeploy/app/art/03.jpg\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();

  valor[AJ_TEMA] = 1; /* Pink accent intentionally vivid to catch any forbidden halo */
  valor[AJ_VIDRO] = 0;
  valor[AJ_ANIM] = 0;
  perfilsel_iniciar();
  for (int i = 0; i < 15; i++) {
    quadroIni();
    perfilsel_atualizar(1.0f / 60.0f, 1000u + (Uint32)(i * 16));
    perfilsel_desenhar(1000u + (Uint32)(i * 16));
    SDL_GL_SwapWindow(win);
  }
  SDL_Event okDown = {0}, okUp = {0};
  okDown.type = SDL_KEYDOWN; okDown.key.state = SDL_PRESSED; okDown.key.keysym.sym = SDLK_RETURN;
  okUp.type = SDL_KEYUP; okUp.key.state = SDL_RELEASED; okUp.key.keysym.sym = SDLK_RETURN;
  perfilsel_evento(&okDown);
  perfilsel_evento(&okUp);

  for (int modo = 0; modo < 2; modo++) {
    valor[AJ_VIDRO] = modo; /* 0 = Glass, 1 = Solido */
    for (int i = 0; i < 45; i++) {
      quadroIni();
      perfilsel_atualizar(1.0f / 60.0f, 2000u + (Uint32)(i * 16));
      perfilsel_desenhar(2000u + (Uint32)(i * 16));
      if (i == 44) {
        /* G-03/G-06: circular 96 px keys, 114 px pitch. Focused "5" centered at (960, 702). */
        unsigned char paper[3], minGlyph[3] = { 255, 255, 255 }, focOut[3], restOut[3];
        px(930, 702, paper);
        int expR = (int)((NV_C_OSK_FOCUS_PAPER >> 24) & 255u);
        int expG = (int)((NV_C_OSK_FOCUS_PAPER >> 16) & 255u);
        int expB = (int)((NV_C_OSK_FOCUS_PAPER >> 8) & 255u);
        assert(abs((int)paper[0] - expR) <= 8 &&
               abs((int)paper[1] - expG) <= 8 &&
               abs((int)paper[2] - expB) <= 8);

        for (int gy = 687; gy <= 717; gy++) {
          for (int gx = 949; gx <= 971; gx++) {
            unsigned char c[3];
            px(gx, gy, c);
            if ((int)c[0] + (int)c[1] + (int)c[2] <
                (int)minGlyph[0] + (int)minGlyph[1] + (int)minGlyph[2]) {
              memcpy(minGlyph, c, 3);
            }
          }
        }
        assert(minGlyph[0] < 95 && minGlyph[1] < 95 && minGlyph[2] < 95);

        /* Zero external glow/halo 6 px above key "5" vs symmetric spot above rest key "4" */
        px(960, 648, focOut);
        px(846, 648, restOut);
        assert(abs((int)focOut[0] - (int)restOut[0]) <= 5 &&
               abs((int)focOut[1] - (int)restOut[1]) <= 5 &&
               abs((int)focOut[2] - (int)restOut[2]) <= 5);
        salvarPng(dir, modo == 0 ? "c1_d31_pin_glass" : "c1_d31_pin_solido");
      }
      SDL_GL_SwapWindow(win);
    }
  }
  /* G-03/G-06: aj_delete centered at (1074, 930), index 11 (right -> down -> down from "5"). */
  valor[AJ_VIDRO] = 0;
  SDL_Keycode nav[3] = { SDLK_RIGHT, SDLK_DOWN, SDLK_DOWN };
  for (int n = 0; n < 3; n++) {
    SDL_Event kd = {0}, ku = {0};
    kd.type = SDL_KEYDOWN; kd.key.state = SDL_PRESSED; kd.key.keysym.sym = nav[n];
    ku.type = SDL_KEYUP; ku.key.state = SDL_RELEASED; ku.key.keysym.sym = nav[n];
    perfilsel_evento(&kd);
    perfilsel_evento(&ku);
  }
  for (int i = 0; i < 45; i++) {
    quadroIni();
    perfilsel_atualizar(1.0f / 60.0f, 3000u + (Uint32)(i * 16));
    perfilsel_desenhar(3000u + (Uint32)(i * 16));
    if (i == 44) {
      unsigned char paper[3], minDel[3] = { 255, 255, 255 };
      px(1044, 930, paper);
      int expR = (int)((NV_C_OSK_FOCUS_PAPER >> 24) & 255u);
      int expG = (int)((NV_C_OSK_FOCUS_PAPER >> 16) & 255u);
      int expB = (int)((NV_C_OSK_FOCUS_PAPER >> 8) & 255u);
      assert(abs((int)paper[0] - expR) <= 8 &&
             abs((int)paper[1] - expG) <= 8 &&
             abs((int)paper[2] - expB) <= 8);
      for (int gy = 908; gy <= 952; gy++) {
        for (int gx = 1052; gx <= 1096; gx++) {
          unsigned char c[3];
          px(gx, gy, c);
          if ((int)c[0] + (int)c[1] + (int)c[2] <
              (int)minDel[0] + (int)minDel[1] + (int)minDel[2]) {
            memcpy(minDel, c, 3);
          }
        }
      }
      assert(minDel[0] < 95 && minDel[1] < 95 && minDel[2] < 95);
      salvarPng(dir, "c1_d31_pin_del_glass");
    }
    SDL_GL_SwapWindow(win);
  }
  printf("D31 P-06 PIN Glass + Solido OK\n");
}

int main(void) {
  char dir[1024];
  const char *outDir = getenv("F09_C1_STAGE");
  snprintf(dir, sizeof dir, "%s/f09-c1-render-XXXXXX", nvt_dir());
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

  SDL_Window *win = SDL_CreateWindow("f09_c1_render", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win && SDL_GL_CreateContext(win));
  SDL_GL_SetSwapInterval(0);
  int ww=0,wh=0,dw=0,dh=0; SDL_GetWindowSize(win,&ww,&wh); SDL_GL_GetDrawableSize(win,&dw,&dh); printf("WIN=%dx%d DRAW=%dx%d layout_tv=%d\n",ww,wh,dw,dh,layout_tv_ativo()); fflush(stdout);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  layout_tela_definir(W, H);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  ajustes_iniciar();
  gpun_definir_nivel(0);
  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;

  GLuint t0 = 0, t1 = 0, t2 = 0;
  for (int i = 0; i < 30 && (!t0 || !t1 || !t2); i++) {
    tex_novo_quadro();
    tex_bombear(12);
    t0 = tex_obter("deploy/app/art/00.jpg");
    t1 = tex_obter("deploy/app/art/03.jpg");
    t2 = tex_obter("deploy/app/art/07.jpg");
    SDL_Delay(5);
  }

  testarB13(win, outDir);
  testarD25Comp1P6(win, t0, t1, t2, outDir);
  testarP5Blur(win, t0, t1, t2, outDir);
  testarD31Pin(win, outDir);

  printf("f09_c1_render: tudo ok\n");
  return 0;
}
