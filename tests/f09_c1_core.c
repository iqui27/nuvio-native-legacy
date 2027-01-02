#include "modal21.h"
#include "layout.h"
#include "text.h"
#include "ajustes.h"
#include "anim.h"
#include "movfoco.h"
#include "padrao_nuvio.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int stVidro = 1, stContorno = 1, stReduzida = 0, stLeves = 0, stMinimos = 0;
static unsigned stTintaAcento = NV_C_OSK_FOCUS_INK >> 8;
int gfx_vidro_sem_aro = 0;
int layout_modo_mobile(void) { return 0; }
static int cntFocoDraw = 0, cntMatTv = 0, cntBlurObter = 0, cntCor = 0, cntTxtDraw = 0;
static int cntRecortePush = 0, cntRecortePop = 0;
static GfxRect lastRecorte = {0};
static int lastTxtEstilo = -1;
static char lastTxtStr[128] = "";
static unsigned lastVeuCor = 0;
static float lastVeuAlpha = 0.0f;
static float lastFioW = 0.0f;

int ajustes_vidro(void) { return stVidro; }
int ajustes_vidro_contorno(void) { return stContorno; }
int ajustes_animacoes_reduzidas(void) { return stReduzida; }
int ajustes_relogio_negrito(void) { return 0; }
unsigned ajustes_tinta_sobre_acento(void) { return stTintaAcento; }
unsigned gfx_mat_foco_tinta(void) { return 0x0B0C0EFFu; }
int gfx_efeitos_leves(void) { return stLeves; }
int gfx_efeitos_minimos(void) { return stMinimos; }

GLuint gfx_modal_blur_obter(void) { cntBlurObter++; return 77u; }
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { (void)tex; return 0u; }

GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  cntRecortePush++;
  lastRecorte = (GfxRect){ x, y, w, h };
  return (GfxRecorteAnt){ 1, { 11, 22, 33, 44 } };
}

void gfx_recorte_voltar(GfxRecorteAnt ant) {
  (void)ant;
  cntRecortePop++;
}

float gfx_escala(void) { return 1.0f; }

void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio;
  cntCor++;
  if (r.w >= NV_TELA_W - 1.0f && r.h >= NV_TELA_H - 1.0f &&
      cr == 0.0f && cg == 0.0f && cb == 0.0f) {
    lastVeuAlpha = a;
    lastVeuCor = ((unsigned)lroundf(cr * 255.0f) << 24) |
                 ((unsigned)lroundf(cg * 255.0f) << 16) |
                 ((unsigned)lroundf(cb * 255.0f) << 8);
  } else if (fabsf(r.h - MODAL21_P6_FIO_H) < 0.1f) {
    lastFioW = r.w;
  }
}

void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)a;
}

void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}

void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  (void)r; (void)raio; (void)a;
  cntMatTv++;
  if (papel == GFX_MAT_FOCO) cntFocoDraw++;
}

void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio,
                    float cr, float cg, float cb, float a,
                    GfxRect rec, float recRaio, float recA) {
  (void)s; (void)foco; (void)parx; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)a; (void)rec; (void)recRaio; (void)recA;
}

TxtLinha txt_linha(TxtEstilo est, const char *texto, int r, int g, int b, int a) {
  (void)r; (void)g; (void)b; (void)a;
  lastTxtEstilo = (int)est;
  snprintf(lastTxtStr, sizeof lastTxtStr, "%s", texto ? texto : "");
  int pesoMult = (est == TXT_PAPEL_BODY_L_STRONG) ? 12 : 10;
  TxtLinha l = { .tex = 1u, .w = (int)(texto ? strlen(texto) * (size_t)pesoMult : 0u), .h = 24 };
  return l;
}

TxtLinha txt_linha_corta(TxtEstilo est, const char *texto, int r, int g, int b, int a, float maxW) {
  (void)maxW;
  return txt_linha(est, texto, r, g, b, a);
}

float txt_bloco_corta_bruto(TxtEstilo est, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)leading; (void)maxLinhas;
  lastTxtEstilo = (int)est;
  snprintf(lastTxtStr, sizeof lastTxtStr, "%s", s ? s : "");
  if (alpha > 0.0f) cntTxtDraw++;
  return 28.0f;
}

void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)l; (void)x; (void)y; (void)alpha;
  cntTxtDraw++;
}
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) {
  (void)r; (void)g; (void)b;
  txt_desenhar_alpha(l, x, y, alpha);
}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
static GfxTransforma trAgora = { 0, 0, 0, 1, 0, 0 };
static float maiorEscala = 1.0f;
static MovPose poseBotao = { 1, 0, 0 };   /* a do ultimo botao desenhado */
GfxTransforma gfx_transforma_ler(void) { return trAgora; }
void gfx_transforma_por(GfxTransforma t) { trAgora = t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy;
  trAgora = (GfxTransforma){ 1, 0, 0, s, dx, dy };
  if (s > maiorEscala) maiorEscala = s;
  poseBotao = (MovPose){ s, dx, dy };
}

static SDL_Event mkKey(Uint32 tipo, SDL_Keycode sym, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.state = (tipo == SDL_KEYDOWN) ? SDL_PRESSED : SDL_RELEASED;
  e.key.repeat = (Uint8)repeat;
  e.key.keysym.sym = sym;
  return e;
}

static void testarBotoesD25Comp1(void) {
  float wEst = modal21_botao_largura("Use QR code", NULL);
  float wP6 = modal21_p6_largura("Remover da fileira", "Remover?");
  assert(wEst > 100.0f);
  assert(wP6 >= modal21_botao_largura("Remover da fileira", NULL));
  assert(wP6 >= modal21_botao_largura("Remover?", NULL));
  float wIcoNull = modal21_botao_largura(NULL, "aj_play");
  float wIcoVazio = modal21_botao_largura("", "aj_play");
  float wExpIco = MODAL21_BOTAO_PAD_X * 2.0f + MODAL21_BOTAO_ICONE;
  assert(fabsf(wIcoNull - wExpIco) < 0.01f);
  assert(fabsf(wIcoVazio - wExpIco) < 0.01f);

  cntFocoDraw = cntCor = cntTxtDraw = 0;
  modal21_botao((GfxRect){ 100.0f, 100.0f, 0.0f, MODAL21_BOTAO_H },
                "Use QR code", NULL, 0, MODAL21_BTN_NORMAL, 1.0f);
  assert(cntFocoDraw == 0);
  assert(cntCor == 0);
  assert(lastTxtEstilo == TXT_PAPEL_BODY_L);
  assert(cntTxtDraw == 1);

  modal21_botao((GfxRect){ 100.0f, 100.0f, 0.0f, MODAL21_BOTAO_H },
                "Use QR code", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
  assert(cntFocoDraw == 1);
  assert(lastTxtEstilo == TXT_PAPEL_BODY_L_STRONG);

  cntFocoDraw = 0;
  modal21_botao((GfxRect){ 100.0f, 100.0f, 0.0f, MODAL21_BOTAO_H },
                "Unavailable", NULL, 1, MODAL21_BTN_DESABILITADO, 1.0f);
  assert(cntFocoDraw == 0);
  assert(lastTxtEstilo == TXT_PAPEL_BODY_L);
}

/* O botao cresce no lugar, chega do lado da seta, abre espaco, afunda e cede na ponta. */
static void quadroBotoes(int foco) {
  anim_quadro_id++;
  poseBotao = (MovPose){ 1, 0, 0 };
  modal21_botao((GfxRect){ 100, 100, 200, MODAL21_BOTAO_H }, "Um", NULL, foco == 0, MODAL21_BTN_NORMAL, 1.0f);
  poseBotao = (MovPose){ 1, 0, 0 };
  modal21_botao((GfxRect){ 312, 100, 200, MODAL21_BOTAO_H }, "Dois", NULL, foco == 1, MODAL21_BTN_NORMAL, 1.0f);
}
static void testarBotaoMovimento(void) {
  anim_dt_quadro = 1.0f / 60.0f;
  for (int i = 0; i < 40; i++) quadroBotoes(0);
  assert(fabsf(poseBotao.dx - MOVF_VIZ_PX) < 0.1f && poseBotao.s == 1.0f);
  maiorEscala = 1.0f;
  quadroBotoes(1);
  assert(poseBotao.dx < 0.0f);                     /* veio da esquerda */
  for (int i = 0; i < 60; i++) quadroBotoes(1);
  assert(maiorEscala > MOVF_BOTAO && maiorEscala < 1.07f);   /* repique curto */
  assert(fabsf(poseBotao.s - MOVF_BOTAO) < 0.001f && fabsf(poseBotao.dx) < 0.1f);
  /* A ponta: a seta que nao mudou de botao faz ceder; a que foi gasta em outra coisa, nao. */
  modal21_botao_seta(0);
  for (int i = 0; i < 4; i++) quadroBotoes(1);
  assert(fabsf(poseBotao.dx) < 0.1f);
  modal21_botao_seta(1);
  float maior = 0.0f;
  for (int i = 0; i < 40; i++) { quadroBotoes(1); if (poseBotao.dx > maior) maior = poseBotao.dx; }
  assert(maior > 1.0f && maior < 6.0f && fabsf(poseBotao.dx) < 0.1f);
  /* O OK afunda e solta. */
  for (int i = 0; i < 6; i++) { pn_toque_passo(1, anim_dt_quadro, 0); quadroBotoes(1); }
  assert(poseBotao.s < 1.0f);
  for (int i = 0; i < 60; i++) { pn_toque_passo(0, anim_dt_quadro, 0); quadroBotoes(1); }
  assert(fabsf(poseBotao.s - MOVF_BOTAO) < 0.002f);
  /* Botao que nasce com o OK ainda no fundo nao afunda. */
  pn_toque = 1.0f;
  anim_quadro_id += 60;
  quadroBotoes(1);
  assert(poseBotao.s >= 1.0f);
  pn_toque = 0.0f;
  /* Linha larga: so acende. */
  anim_quadro_id++;
  poseBotao = (MovPose){ 1, 0, 0 };
  gfx_transforma_por(modal21_botao_mover((GfxRect){ 0, 0, 900, 70 }, "Linha", 1.0f, 1));
  assert(poseBotao.s == 1.0f && poseBotao.dy == 0.0f);
  anim_politica_reduzida = 1;
  quadroBotoes(0); quadroBotoes(1);
  assert(poseBotao.s == 1.0f && poseBotao.dx == 0.0f);
  anim_politica_reduzida = 0;
  anim_dt_quadro = 0.0f;
}

static void testarP6(void) {
  Modal21P6 p = {0};
  modal21_p6_resetar(&p);
  assert(!p.armado && !p.focado);

  /* Cannot arm while unfocused (safe initial focus rests elsewhere, e.g., Play). */
  SDL_Event okDown = mkKey(SDL_KEYDOWN, SDLK_RETURN, 0);
  SDL_Event okRep = mkKey(SDL_KEYDOWN, SDLK_RETURN, 1);
  SDL_Event okUp = mkKey(SDL_KEYUP, SDLK_RETURN, 0);
  assert(modal21_p6_evento(&p, &okDown, 1000u) == MODAL21_P6_NADA);

  assert(modal21_p6_foco(&p, 1) == MODAL21_P6_NADA);
  assert(modal21_p6_evento(&p, &okDown, 1000u) == MODAL21_P6_ARMOU);
  assert(p.armado == 1 && p.esperandoSoltura == 1);

  /* Hairline linear countdown 1.0 -> 0.5 -> 0.0 over 3000 ms */
  assert(fabsf(modal21_p6_fio_frac(&p, 1000u, 0) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_p6_fio_frac(&p, 2500u, 0) - 0.5f) < 1e-4f);
  assert(fabsf(modal21_p6_fio_frac(&p, 4000u, 0) - 0.0f) < 1e-4f);
  /* Reduced Motion keeps static 100% hairline while armed */
  assert(fabsf(modal21_p6_fio_frac(&p, 2500u, 1) - 1.0f) < 1e-4f);

  /* Held repeat, unrelated OK keyup, or keydown before matching keyup must NEVER confirm */
  SDL_Event spaceUp = mkKey(SDL_KEYUP, SDLK_SPACE, 0);
  assert(modal21_p6_evento(&p, &spaceUp, 1350u) == MODAL21_P6_NADA);
  assert(p.esperandoSoltura == 1);
  assert(modal21_p6_evento(&p, &okRep, 1400u) == MODAL21_P6_NADA);
  assert(modal21_p6_evento(&p, &okDown, 1500u) == MODAL21_P6_NADA);
  assert(p.armado == 1);

  /* Draw armed hairline width proportional */
  stReduzida = 0;
  lastFioW = 0.0f;
  modal21_p6_desenhar(&p, (GfxRect){ 200.0f, 300.0f, 300.0f, MODAL21_BOTAO_H },
                      "Remover da fileira", "Remover?", 1, 2500u, 1.0f);
  float maxW = 300.0f - 2.0f * MODAL21_P6_FIO_INSET;
  assert(fabsf(lastFioW - maxW * 0.5f) < 0.05f);

  /* Release key, then 2nd deliberate OK confirms while keeping release lock */
  assert(modal21_p6_evento(&p, &okUp, 1600u) == MODAL21_P6_NADA);
  assert(modal21_p6_evento(&p, &okDown, 2600u) == MODAL21_P6_CONFIRMOU);
  assert(!p.armado && p.esperandoSoltura == 1);
  assert(modal21_p6_evento(&p, &okDown, 2650u) == MODAL21_P6_NADA);
  assert(!p.armado);

  /* Dry expiration at 3000 ms */
  assert(modal21_p6_evento(&p, &okUp, 2700u) == MODAL21_P6_NADA);
  assert(modal21_p6_evento(&p, &okDown, 5000u) == MODAL21_P6_ARMOU);
  assert(modal21_p6_evento(&p, &okUp, 5100u) == MODAL21_P6_NADA);
  assert(modal21_p6_atualizar(&p, 7999u) == MODAL21_P6_NADA);
  assert(modal21_p6_atualizar(&p, 8000u) == MODAL21_P6_EXPIROU);
  assert(!p.armado);
  assert(modal21_p6_evento(&p, &okDown, 8100u) == MODAL21_P6_ARMOU);

  /* Window focus loss clears release lock; draw enforces 3 s expiry before atualizar() */
  assert(p.esperandoSoltura == 1);
  SDL_Event focoLost = {0};
  focoLost.type = SDL_WINDOWEVENT;
  focoLost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(modal21_p6_evento(&p, &focoLost, 8150u) == MODAL21_P6_NADA);
  assert(p.esperandoSoltura == 0 && p.esperandoSolturaId == 0);
  assert(modal21_p6_foco(&p, 0) == MODAL21_P6_DESARMOU);
  assert(!p.armado);

  assert(modal21_p6_foco(&p, 1) == MODAL21_P6_NADA);
  assert(modal21_p6_evento(&p, &okDown, 9000u) == MODAL21_P6_ARMOU);
  assert(modal21_p6_evento(&p, &okUp, 9050u) == MODAL21_P6_NADA);
  assert(fabsf(modal21_p6_fio_frac(&p, 12000u, 1) - 0.0f) < 1e-4f);
  stReduzida = 0; lastFioW = 0.0f; lastTxtStr[0] = 0;
  modal21_p6_desenhar(&p, (GfxRect){ 200.0f, 300.0f, 300.0f, MODAL21_BOTAO_H },
                      "Remover da fileira", "Remover?", 1, 12000u, 1.0f);
  assert(strcmp(lastTxtStr, "Remover da fileira") == 0 && lastFioW == 0.0f);
  stReduzida = 1; lastFioW = 0.0f; lastTxtStr[0] = 0;
  modal21_p6_desenhar(&p, (GfxRect){ 200.0f, 300.0f, 300.0f, MODAL21_BOTAO_H },
                      "Remover da fileira", "Remover?", 1, 12000u, 1.0f);
  assert(strcmp(lastTxtStr, "Remover da fileira") == 0 && lastFioW == 0.0f);
  stReduzida = 0;
  assert(modal21_p6_foco(&p, 0) == MODAL21_P6_DESARMOU);
}

static void testarP5(void) {
  assert(fabsf(modal21_curva_abrir(0.0f)) < 1e-5f);
  assert(fabsf(modal21_curva_abrir(1.0f) - 1.0f) < 1e-5f);
  assert(modal21_curva_abrir(0.5f) > 0.80f);
  assert(fabsf(modal21_curva_fechar(0.0f)) < 1e-5f);
  assert(fabsf(modal21_curva_fechar(1.0f) - 1.0f) < 1e-5f);
  assert(modal21_curva_fechar(0.5f) < 0.35f);
  assert(fabsf(modal21_curva_tela(0.0f)) < 1e-5f);
  assert(fabsf(modal21_curva_tela(1.0f) - 1.0f) < 1e-5f);

  GfxRect orig = modal21_p5_origem_padrao();
  GfxRect dest = modal21_p5_destino_pergunta(360.0f);
  assert(fabsf(dest.w - 840.0f) < 0.1f);
  assert(fabsf(dest.x - 540.0f) < 0.1f);
  assert(fabsf(dest.y - 360.0f) < 0.1f);

  Modal21P5 m;
  memset(&m, 0, sizeof m);
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 1, 0) == 1);
  assert(m.estado == M21_ABRINDO);
  assert(m.durMs == 320.0f);
  assert(modal21_p5_capsula_oculta(&m) == 1);

  float dx = 0.0f, dy = 0.0f;
  modal21_p5_relogio_inset(&m, &dx, &dy);
  assert(fabsf(dx - 22.0f) < 0.01f && fabsf(dy - 12.0f) < 0.01f);

  /* Input gating while alfa < 1.0f: arrows consumed, held OK blocked across finish */
  modal21_p5_atualizar(&m, 0.016f);
  assert(m.alfaConteudo < 1.0f);
  int act = 0, back = 0;
  SDL_Event arrowDown = mkKey(SDL_KEYDOWN, SDLK_DOWN, 0);
  SDL_Event okDown = mkKey(SDL_KEYDOWN, SDLK_RETURN, 0);
  SDL_Event okUp = mkKey(SDL_KEYUP, SDLK_RETURN, 0);
  assert(modal21_p5_evento(&m, &arrowDown, &act, &back) == 1 && act == 0);
  assert(modal21_p5_evento(&m, &okDown, &act, &back) == 1 && act == 0);

  float maior = 0.0f;
  for (int i = 0; i < 40; i++) {
    modal21_p5_atualizar(&m, 0.016f);
    if (m.curRect.w > maior) maior = m.curRect.w;
    assert(m.p >= 0.0f && m.p <= 1.0f && m.veuA <= 1.0f);
  }
  assert(maior > dest.w && maior < dest.w * 1.012f);   /* passa do ponto de leve */
  assert(!m.assentando);
  assert(m.estado == M21_ABERTO && fabsf(m.alfaConteudo - 1.0f) < 1e-4f);
  assert(modal21_p5_pode_ativar(&m) == 0);
  assert(modal21_p5_evento(&m, &okDown, &act, &back) == 1 && act == 0);
  modal21_p5_evento(&m, &okUp, &act, &back);
  assert(modal21_p5_pode_ativar(&m) == 1);
  assert(modal21_p5_evento(&m, &okDown, &act, &back) == 1 && act == 1);
  assert(fabsf(m.curRect.w - dest.w) < 0.1f && fabsf(m.curRaio - NV_R_ISLAND) < 0.1f);
  modal21_p5_relogio_inset(&m, &dx, &dy);
  assert(fabsf(dx - 48.0f) < 0.01f && fabsf(dy - 48.0f) < 0.01f);

  /* Voltar no meio da abertura: nenhum salto; reabrir no meio da saida parte de onde esta */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);
  for (int i = 0; i < 6; i++) modal21_p5_atualizar(&m, 0.016f); /* 96 ms */
  assert(modal21_p5_capsula_oculta(&m) == 1);
  GfxRect antes = m.curRect;
  SDL_Event backDown = mkKey(SDL_KEYDOWN, SDLK_AC_BACK, 0);
  assert(modal21_p5_evento(&m, &backDown, &act, &back) == 1 && back == 0);
  assert(m.estado == M21_FECHANDO);
  assert(m.molaV < 0.0f);   /* a velocidade continua: a forma ainda freia antes de voltar */
  assert(fabsf(m.curRect.x - antes.x) < 0.01f && fabsf(m.curRect.w - antes.w) < 0.01f);
  assert(modal21_p5_capsula_oculta(&m) == 1);
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);
  assert(m.estado == M21_ABRINDO && fabsf(m.curRect.w - antes.w) < 0.01f && m.molaV > 0.0f);
  modal21_p5_atualizar(&m, 0.016f);
  assert(m.curRect.w > antes.w);
  assert(modal21_p5_fechar(&m) == 1);
  for (int i = 0; i < 19; i++) modal21_p5_atualizar(&m, 0.016f);
  assert(m.estado == M21_FECHADO && modal21_p5_capsula_oculta(&m) == 0);

  /* Dropped frames (>2 consecutive dt > 33.3 ms) */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);
  modal21_p5_atualizar(&m, 0.040f);
  modal21_p5_atualizar(&m, 0.040f);
  modal21_p5_atualizar(&m, 0.040f);
  assert(m.estado == M21_SNAP_ABRINDO);
  assert(fabsf(m.curRect.x - dest.x) < 0.1f && fabsf(m.curRect.w - dest.w) < 0.1f);
  modal21_p5_atualizar(&m, 0.016f);
  assert(m.estado == M21_SNAP_ABRINDO || m.estado == M21_ABERTO);
  assert(modal21_p5_fechar(&m) == 1);
  modal21_p5_atualizar(&m, 0.040f);
  modal21_p5_atualizar(&m, 0.040f);
  modal21_p5_atualizar(&m, 0.040f);
  assert(m.estado == M21_FECHADO);

  /* Reduced Motion: Pergunta & Folha keep 120 ms linear fade, no geometry morph */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_FOLHA, orig, orig.h * 0.5f,
                          modal21_p5_destino_folha(640.0f, 920.0f), NV_R_ISLAND, 1, 0, 1) == 1);
  assert(m.estado == M21_ABRINDO && m.durMs == 120.0f && fabsf(m.curRect.w - 640.0f) < 0.1f);
  modal21_p5_atualizar(&m, 0.060f);
  assert(fabsf(m.alfaConteudo - 0.5f) < 0.02f);
  assert(modal21_p5_fechar(&m) == 1);
  assert(fabsf(m.durMs - 60.0f) < 2.0f);
  modal21_p5_atualizar(&m, 0.065f);
  assert(m.estado == M21_FECHADO);

  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 1) == 1);
  assert(m.estado == M21_ABRINDO && m.durMs == 120.0f && fabsf(m.curRect.x - dest.x) < 0.1f);
  modal21_p5_atualizar(&m, 0.060f);
  assert(fabsf(m.alfaConteudo - 0.5f) < 0.02f);
  modal21_p5_atualizar(&m, 0.060f);
  assert(m.estado == M21_ABERTO && fabsf(m.alfaConteudo - 1.0f) < 1e-4f);
  assert(modal21_p5_fechar(&m) == 1 && m.estado == M21_FECHANDO && fabsf(m.durMs - 120.0f) < 0.1f);
  modal21_p5_atualizar(&m, 0.120f);
  assert(m.estado == M21_FECHADO);

  /* MT (MODAL21_FORMA_TELA) in Reduced Motion: the same 120 ms fade in place, never a cut */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_TELA, orig, orig.h * 0.5f,
                          (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 1, 0, 1) == 1);
  assert(m.estado == M21_ABRINDO && fabsf(m.durMs - 120.0f) < 0.1f && m.alfaConteudo == 0.0f);
  assert(fabsf(m.curRect.w - NV_TELA_W) < 0.1f);
  modal21_p5_atualizar(&m, 0.060f);
  assert(fabsf(m.formaA - 0.5f) < 0.02f && fabsf(m.curRect.w - NV_TELA_W) < 0.1f);
  modal21_p5_atualizar(&m, 0.060f);
  assert(m.estado == M21_ABERTO && fabsf(m.alfaConteudo - 1.0f) < 1e-4f);
  assert(modal21_p5_fechar(&m) == 1 && m.estado == M21_FECHANDO && fabsf(m.durMs - 120.0f) < 0.1f);
  modal21_p5_atualizar(&m, 0.120f);
  assert(m.estado == M21_FECHADO);

  /* Tela morph (500 ms) + Blur budget Glass vs Solido + Veil tokens */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_TELA, orig, orig.h * 0.5f,
                          (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0) == 1);
  assert(m.durMs == 500.0f);
  assert(modal21_p5_capsula_oculta(&m) == 0);
  modal21_p5_atualizar(&m, 0.500f);
  assert(m.estado == M21_ABERTO && modal21_p5_capsula_oculta(&m) == 0);

  stVidro = 1; cntBlurObter = 0; lastVeuAlpha = 0.0f;
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(cntBlurObter == 1);
  assert(lastVeuCor == 0u && fabsf(lastVeuAlpha - GFX_TOK_A(NV_C_VEU_TELA_VIDRO)) < 0.005f);

  stVidro = 0; cntBlurObter = 0; lastVeuAlpha = 0.0f;
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(cntBlurObter == 0);
  assert(fabsf(lastVeuAlpha - GFX_TOK_A(NV_C_VEU_TELA_SOLIDO)) < 0.005f);

  /* Light effects tier: zero blur captures, zero material_tv pass-through, keeps Glass veil */
  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 0, 0) == 1);
  modal21_p5_atualizar(&m, 0.400f);
  assert(m.estado == M21_ABERTO);
  modal21_p5_atualizar(&m, 1.0f);   /* assenta */
  stVidro = 1; stLeves = 1; stMinimos = 0;
  cntBlurObter = 0; cntMatTv = 0; lastVeuAlpha = 0.0f;
  modal21_p5_desenhar_fundo(&m, 1.0f);
  assert(cntBlurObter == 0 && cntMatTv == 0);
  assert(lastVeuCor == 0u && fabsf(lastVeuAlpha - GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO)) < 0.005f);
  stLeves = 0;

  /* P5 content clip helpers + edge cases (reduzida t=0, snap a=0, keyup/focus) */
  cntRecortePush = cntRecortePop = 0;
  GfxRecorteAnt recAnt = modal21_p5_recorte_iniciar(&m);
  assert(cntRecortePush == 1 && fabsf(lastRecorte.w - dest.w) < 0.01f);
  modal21_p5_recorte_encerrar(recAnt);
  assert(cntRecortePop == 1);

  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 0, 0, 1) == 1);
  assert(modal21_p5_capsula_oculta(&m) == 0);
  assert(modal21_p5_fechar(&m) == 1 && m.estado == M21_FECHADO);

  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 0, 0, 0) == 1);
  m.estado = M21_SNAP_ABRINDO; m.formaA = 1.0f; m.alfaConteudo = 0.0f;
  assert(modal21_p5_fechar(&m) == 1 && m.estado == M21_FECHANDO && fabsf(m.durMs - 120.0f) < 0.1f);
  assert(modal21_p5_capsula_oculta(&m) == 0);
  SDL_Event arrowUp = mkKey(SDL_KEYUP, SDLK_DOWN, 0);
  SDL_Event focoLost = {0}; focoLost.type = SDL_WINDOWEVENT; focoLost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(modal21_p5_evento(&m, &arrowUp, &act, &back) == 0);
  assert(modal21_p5_evento(&m, &okUp, &act, &back) == 0);
  assert(modal21_p5_evento(&m, &focoLost, &act, &back) == 0);
  assert(modal21_p5_evento(&m, &arrowDown, &act, &back) == 1);
  modal21_p5_atualizar(&m, 0.200f);
  assert(m.estado == M21_FECHADO);

  assert(modal21_p5_abrir(&m, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                          dest, NV_R_ISLAND, 1, 1, 0) == 1);
  modal21_p5_atualizar(&m, 0.016f);
  assert(modal21_p5_evento(&m, &okDown, &act, &back) == 1);
  SDL_Event spaceUp = mkKey(SDL_KEYUP, SDLK_SPACE, 0);
  assert(modal21_p5_evento(&m, &spaceUp, &act, &back) == 0 && m.okBloqueadoAntesAlfa1 == 1);
  assert(modal21_p5_evento(&m, &focoLost, &act, &back) == 0);
  assert(!m.esperandoSolturaAbrir && !m.okBloqueadoAntesAlfa1);

  /* T1-T7b single-surface linear entry (55% -> 100% in 160 ms, instant cut in RM) & A6 breathing pulse */
  assert(fabsf(modal21_crossfade(0.0f, 160.0f, 0) - 0.55f) < 1e-4f);
  assert(fabsf(modal21_crossfade(80.0f, 160.0f, 0) - 0.775f) < 1e-4f);
  assert(fabsf(modal21_crossfade(160.0f, 160.0f, 0) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_crossfade(0.0f, 160.0f, 1) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_crossfade(1.0f, 160.0f, 1) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_pulso(0u, 0) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_pulso(500u, 0) - 0.725f) < 1e-4f);
  assert(fabsf(modal21_pulso(1000u, 0) - 0.45f) < 1e-4f);
  assert(fabsf(modal21_pulso(2000u, 0) - 1.0f) < 1e-4f);
  assert(fabsf(modal21_pulso(500u, 1) - 0.66f) < 1e-4f);
}

int main(void) {
  testarBotoesD25Comp1();
  testarBotaoMovimento();
  testarP6();
  testarP5();

  /* G02 error helper + static modal21_desenhar_fundo + modal21_botoes_dividir */
  {
    GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
    GfxRect box = modal21_p5_destino_pergunta(244.0f);
    stVidro = 1; stLeves = 0; stMinimos = 0;
    cntBlurObter = 0; cntMatTv = 0; cntTxtDraw = 0;
    modal21_desenhar_fundo(tela, box, (float)NV_R_ISLAND_MODAL, 1.0f);
    assert(cntBlurObter == 1 && cntMatTv == 1);
    stVidro = 0;
    modal21_desenhar_fundo(tela, box, (float)NV_R_ISLAND_MODAL, 1.0f);
    assert(cntMatTv == 2);
    modal21_desenhar_erro_rotulos(box, "Erro", "Mensagem de erro detalhada", "21:30", "A",
                                  NV_C_AVATAR_VIOLET, "Tentar de novo", "Fechar", 0, 1.0f);
    assert(cntTxtDraw > 0);
    float nat2[2] = { 120.0f, 100.0f }, out2[2] = { 0.0f, 0.0f };
    modal21_botoes_dividir(576.0f, 2, nat2, out2);
    assert(fabsf(out2[0] - out2[1]) < 0.01f && fabsf(out2[0] + out2[1] + MODAL21_BOTAO_GAP - 576.0f) < 0.1f);
  }
  printf("f09_c1_core: tudo ok\n");
  return 0;
}
