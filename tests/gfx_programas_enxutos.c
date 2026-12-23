// Os programas enxutos (gfx.c, PROGRAMAS ENXUTOS) tem de dar a MESMA imagem dos
// corpos inteiros: cada caso e pintado com as variantes desligadas e ligadas.
#define _DEFAULT_SOURCE
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "nv_tokens.h"
#include "text.h"
#include "arte_medida.h"
#include "corviva.h"
#include "gpunivel.h"
#include "layout.h"
#include "legfontes.h"
#include "marco.h"
#include "perftv.h"
#include "tex_cache.h"

int perftv_enabled = 0, perftv_uploads = 0, perftv_blur = 0, perftv_glass = 0;
int arte_medida_ligada = 0, arte_medida_fora = 0;
float nv_cor_fundo_viva[3] = { 0.04f, 0.05f, 0.07f };
float nv_acento_viva[3] = { 0.36f, 0.56f, 0.96f };
float nv_grad_viva[3][3] = { { 0.04f, 0.05f, 0.07f }, { 0.06f, 0.08f, 0.12f }, { 0.03f, 0.04f, 0.06f } };
int nv_grad_ativo = 0;
float nv_ambiente_viva[4][3] = { {0} };
float nv_ambiente_forca = 0.0f;
float nv_tempo_viva = 0.0f;
float nv_luz_viva[3] = { 0.2f, 0.3f, 0.5f };

static int g_testeVidro = 0;
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.36f; *g = 0.56f; *b = 0.96f; }
int ajustes_tinta_foco(void) { return 18; }
int ajustes_vidro(void) { return g_testeVidro; }
int ajustes_vidro_contorno(void) { return g_testeVidro; }
void ajustes_definir_vidro(int ligado) { g_testeVidro = ligado ? 1 : 0; }
int ajustes_home_layout(void) { return 1; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
int ajustes_vidro_fosco(void) { return g_testeVidro; }
static float g_dither = 0.0f;
float ajustes_suavizar_degrades(void) { return g_dither; }
int ajustes_vidro_qualidade(void) { return 2; }
int ajustes_profundidade(void) { return 0; }
float ajustes_profundidade_brilho(void) { return 0.0f; }
int arte_medida_resolver(void) { return 0; }
int arte_medida_amostra(unsigned tex, int modo, float texAsp, int contem,
                        float asp, const float *sub,
                        float x0, float y0, float x1, float y1, const int *clip,
                        int rtW, int rtH, float esc, float pxUnit,
                        int (*dims)(unsigned tex, int *w, int *h),
                        char *out, size_t n) {
  (void)tex; (void)modo; (void)texAsp; (void)contem; (void)asp; (void)sub;
  (void)x0; (void)y0; (void)x1; (void)y1; (void)clip; (void)rtW; (void)rtH;
  (void)esc; (void)pxUnit; (void)dims; (void)out; (void)n;
  return 0;
}
int gpun_fosco_vetado(void) { return 0; }
int gpun_opt_b2(void) { return 1; }
void gpun_descartar_cor(int padrao) { (void)padrao; }
void gpun_opt_b2_atualizar(void) {}
int layout_modo_mobile(void) { return 0; }
const char *legfontes_caminho(int slot) { (void)slot; return NULL; }
unsigned legfontes_revisao(void) { return 0; }
void marco(const char *nome) { (void)nome; }
int tex_dims_gl(unsigned t, int *w, int *h) { (void)t; if (w) *w = 0; if (h) *h = 0; return 0; }
GLuint tex_obter_larg(const char *caminho, float largLayout) { (void)caminho; (void)largLayout; return 0; }
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


extern unsigned gfx_var_desligadas;
enum { W = 1920, H = 1080 };
static GLuint arte, arteAlta;

static GLuint textura(int w, int h) {
  unsigned char *p = malloc((size_t)(w * h * 4));
  GLuint t = 0;
  assert(p);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      unsigned char *q = p + (y * w + x) * 4;
      q[0] = (unsigned char)(40 + x * 180 / w); q[1] = (unsigned char)(30 + y * 200 / h);
      q[2] = (unsigned char)(((x / 16 + y / 16) & 1) ? 210 : 50); q[3] = 255;
    }
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p);
  glBindTexture(GL_TEXTURE_2D, 0);
  gfx_tex_esquecer(0);
  free(p);
  return t;
}
static void card(GfxRect r, float foco, float a) {
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect(r, arte, GFX_CARD, foco, 0, 0, 14.0f / r.h, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
}
static void cCard(void)    { card((GfxRect){ 101.3f, 80.6f, 420, 236 }, 0, 1); card((GfxRect){ 700, 90, 640, 360 }, 0, .6f); }
static void cContem(void) {
  gfx_tex_aspect_atual = 2.0f / 3.0f;
  gfx_rect((GfxRect){ 100, 100, 420, 236 }, arteAlta, GFX_CARD, 0, 0, 0, .06f, 0, 0, 0, 1);
  gfx_tex_aspect_atual = 0;
}
static void cCardVeu(void) {
  gfx_veu_card_por(0.6f, 0.8f);
  card((GfxRect){ 100, 80, 420, 236 }, 0, 1); card((GfxRect){ 700, 90, 640, 360 }, 0, 1);
  gfx_veu_card_limpar();
}
static void cFundo(void)   { const float topo[3] = { .22f, .14f, .05f }; gfx_fundo_din_desenhar(topo, 0.08f); }
static void cFundoTab(void) {   // efeitos leves: o fundo sai da tabela
  gfx_definir_efeitos_leves(1); cFundo(); gfx_ambiente_descarregar(); gfx_definir_efeitos_leves(0);
}
static void vitrine(void) {   // o destaque da Home e a sobra do fundo embaixo dele
  cFundo();
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect((GfxRect){ 0, 0, W, 860 }, arte, GFX_VITRINE, 1, .3f, 1, 0, .4f, 0, 0, 1);
  gfx_tex_aspect_atual = 0;
  gfx_ambiente_descarregar();
}
static void cVitrine(void) { vitrine(); }
static void cVitrineLeve(void) { gfx_definir_efeitos_leves(1); vitrine(); gfx_definir_efeitos_leves(0); }
static void cVitrineRola(void) {   // o destaque subindo e apagando
  cFundo();
  if (gfx_var_desligadas) gfx_ambiente_descarregar();   // a referencia: fundo pintado e a arte misturada por cima
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect((GfxRect){ 0, -260, W, H }, arte, GFX_VITRINE, 1, .3f, 1, 0, .4f, 0, 0, .45f);
  gfx_tex_aspect_atual = 0;
  gfx_ambiente_descarregar();
}
static void duas(float a, float b, GLuint outra, float asp) {   // a troca de destaque
  GfxRect r = { 0, 0, W, 860 };
  cFundo();
  if (!gfx_vitrine_duas(r, arte, 16.0f / 9.0f, a, outra, asp, b, 1, .3f, 1, 0, .4f)) {
    gfx_tex_aspect_atual = asp;
    gfx_rect(r, outra, GFX_VITRINE, 1, .3f, 1, 0, .4f, 0, 0, b);
    gfx_tex_aspect_atual = 16.0f / 9.0f;
    gfx_rect(r, arte, GFX_VITRINE, 1, .3f, 1, 0, .4f, 0, 0, a);
    gfx_tex_aspect_atual = 0;
  }
  gfx_ambiente_descarregar();
}
static void cDuasIni(void)  { duas(.1f, 1.0f, arteAlta, 2.0f / 3.0f); }
static void cDuasMeio(void) { duas(.6f, .7f, arteAlta, 2.0f / 3.0f); }
static void cDuasFim(void)  { duas(.98f, .1f, arteAlta, 2.4f); }
// A troca que empurra, contra os dois lados cortados na tesoura sobre o fundo pintado.
static void empurra(float dA, float dB, int alt) {
  GfxRect r = { 0, 0, W, alt };
  cFundo();
  if (!gfx_vitrine_desliza(r, arte, 16.0f / 9.0f, dA, arteAlta, 2.4f, dB, 1, .3f, 1, .4f)) {
    for (int i = 0; i < 2; i++) {
      float d = i ? dA : dB, x0 = (d < 0 ? 0 : d) * W, x1 = (1 + (d > 0 ? 0 : d)) * W;
      if (x1 <= x0) continue;
      gfx_recorte(x0, 0, x1 - x0, alt);
      gfx_tex_aspect_atual = i ? 16.0f / 9.0f : 2.4f;
      gfx_desliza_atual = d;
      gfx_rect(r, i ? arte : arteAlta, GFX_VITRINE, 1, .3f, 1, 0, .4f, 0, 0, 1);
      gfx_tex_aspect_atual = gfx_desliza_atual = 0;
    }
    gfx_sem_recorte();
  }
  gfx_ambiente_descarregar();
}
static void cEmpurraDir(void) { empurra(.7f, -.3f, H); }
static void cEmpurraEsq(void) { empurra(-.4f, .6f, 860); }
static void cEmpurraIni(void) { empurra(1.0f, 0.0f, H); }
static void cVeuCss(void) {
  gfx_veu_css_base((GfxRect){ 0, 0, 900, H }, 2, 1.0f, 1.0f, 0.60f, 0.0f);
  gfx_veu_css_base((GfxRect){ 900, 0, 900, 700 }, 1, 0.5f, 1.0f, 0.60f, 0.45f);
}
static void cSombra(void) {
  gfx_sombra_caixa((GfxRect){ 200.4f, 200, 420, 236 }, 14, 0, 12, 28, 0x00000073u);
  gfx_sombra_caixa_sob((GfxRect){ 800, 300.7f, 640, 360 }, 14, 0, 18, 40, 0x000000B0u, 1);
  gfx_sombra_caixa((GfxRect){ 1500, 100, 60, 60 }, 14, 0, 12, 40, 0x00000073u);   // pequena: corpo inteiro
}
static void cBrilho(void) {
  int v = gfx_brilho_gerar(arte, 16.0f / 9.0f, 700, 420, 80);
  if (v) gfx_brilho_desenhar(v, (GfxRect){ 300, 200, 700, 420 }, 80, .5f);
}
static void cArte(void) {
  gfx_arte_cover((GfxRect){ 100, 100, 420, 236 }, arte, 16.0f / 9.0f, 14, 0, 1);
  gfx_arte_cover((GfxRect){ 700.5f, 100, 400, 600 }, arte, 16.0f / 9.0f, 20, 1, .5f);
  gfx_arte_cover_pb((GfxRect){ 1200, 100, 420, 236 }, arte, 16.0f / 9.0f, 14, 0, 1, 1);
  gfx_logo((GfxRect){ 1200, 500, 300, 100 }, arte, .8f);
}
static void cArteVeu(void) {
  const float p2[2] = { .35f, 1 }, p3[3] = { 0, .45f, 1 };
  const unsigned c2[2] = { 0x0A0A0D00u, 0x0A0A0DE6u }, c3[3] = { 0x0A0A0D00u, 0x15161AF0u, 0x15161AF0u };
  gfx_arte_cover_veu((GfxRect){ 100, 100, 640, 360 }, arte, 16.0f / 9.0f, 14, 1, 0, 360, 2, p2, c2);
  gfx_arte_cover_veu((GfxRect){ 900, 100, 400, 600 }, arte, 16.0f / 9.0f, 24, 1, 364, 236, 3, p3, c3);
}

static void cArteVeuGrupo(void) { gfx_opacidade_grupo = 0.5f; cArteVeu(); gfx_opacidade_grupo = 1.0f; }   // a fileira entrando

// Os fundos opacos de tela cheia: a diagonal da Agenda e uma mancha curta.
static void cRadial(void) {
  const float K = 6.0f, D = 1.41421f * K, R = D + 0.5f;
  const float pos[2] = { (D - 0.5f) / R, (D + 0.12f) / R };
  const unsigned cor[2] = { 0x15161AFFu, 0x0B0C0EFFu };
  gfx_degrade_radial((GfxRect){ 0, 0, W, H }, 0.5f + K, 0.5f - K, R, R, 2, pos, cor);
}
static void cRadial3(void) {
  const float pos[3] = { 0, .4f, 1 };
  const unsigned cor[3] = { 0x64306CFFu, 0x2A1A30FFu, 0x0B0C0EFFu };
  gfx_degrade_radial((GfxRect){ 0, 0, W, H }, .2f, .3f, .8f, .9f, 3, pos, cor);
}

static void cFundoVeu(void) {   // o fundo da Busca: assado pendente + veu reto
  cRadial3();
  gfx_veu_css_base((GfxRect){ 0, 0, W, H }, 0, 1.0f, 1.0f, 0.60f, 0.45f);
}

// O cartao do titulo e o vizinho, com as rampas de dethero_veus_janela.
static void janela(GfxRect r, float raio, float pg, float e, float a) {
  const float px[3] = { -.08f, .37f, .76f }, py[3] = { .5f, .87f, 1.02f };
  const unsigned cx[3] = { 0x0B0B0CDAu, 0x0B0B0CA6u, 0x0B0B0C00u }, cy[3] = { 0x0B0B0C00u, 0x0B0B0CE6u, 0x0B0B0CFFu };
  unsigned x[3], y[3];
  for (int i = 0; i < 3; i++) {
    x[i] = (cx[i] & ~255u) | (unsigned)((cx[i] & 255u) * a + .5f);
    y[i] = (cy[i] & ~255u) | (unsigned)((cy[i] & 255u) * a + .5f);
  }
  if (gfx_janela_veus(r, arte, 16.0f / 9.0f, raio, pg, e, a, px, x, py, y)) return;
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect(r, arte, GFX_JANELA, 0, pg, e, raio / r.h, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0;
  gfx_degrade_par(r, raio, 3, px, x, 3, py, y);
}
static void cJanela(void) {
  gfx_janela_atual[0] = .068f; gfx_janela_atual[1] = .024f; gfx_janela_atual[2] = .865f; gfx_janela_atual[3] = .952f;
  janela((GfxRect){ 130, 26, 1660, 1028 }, 40, 0, 0, 1);
  janela((GfxRect){ 1824, 26, 1660, 1028 }, 40, 0, 0, .5f);
  gfx_janela_atual[0] = gfx_janela_atual[1] = 0; gfx_janela_atual[2] = gfx_janela_atual[3] = 1;
}

static unsigned char *pinta(void (*f)(void), unsigned desligadas) {
  unsigned char *b = malloc(W * H * 4);
  assert(b);
  gfx_var_desligadas = desligadas;
  gfx_fundo_assado_desligado = desligadas != 0;
  gfx_novo_quadro();
  glClearColor(0.16f, 0.10f, 0.05f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_cor((GfxRect){ 960, 0, 960, H }, 0, .7f, .72f, .75f, 1);
  f();
  gfx_ambiente_descarregar();
  gfx_cor((GfxRect){ 1900, 1060, 4, 4 }, 0, 1, 1, 1, 1);   // solta o que ficou pendente
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, b);
  return b;
}
// `borda`: diferenca aceita na franja de 1 px do canto (arte e veu cortados juntos).
static int caso(const char *nome, void (*f)(void), int tol, long bordaMax) {
  int falhou = 0;
  for (int d = 0; d < 2; d++) {
    long fora = 0; int pior = 0, mudou = 0;
    unsigned char *a, *b;
    g_dither = (float)d;
    a = pinta(f, ~0u); b = pinta(f, 0);
    for (long i = 0; i < (long)W * H * 4; i++) {
      int x = abs((int)a[i] - (int)b[i]);
      if (x > pior) pior = x;
      if (x > tol + d) { fora++; if (getenv("ONDE") && fora % 4001 == 1) printf("  %s x=%ld y=%ld c=%ld a=%d b=%d\n", nome, i / 4 % W, H - 1 - i / 4 / W, i % 4, a[i], b[i]); }
      mudou |= x != 0;
    }
    printf("%s %-10s dither=%d pior=%d fora=%ld%s\n", fora > bordaMax ? "FALHOU" : "ok", nome, d, pior, fora, mudou ? "" : " (identico)");
    falhou |= fora > bordaMax;
    free(a); free(b);
  }
  return falhou;
}

int main(void) {
  SDL_Window *w; SDL_GLContext c;
  int falhou = 0;
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  w = SDL_CreateWindow("enxutos", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && (c = SDL_GL_CreateContext(w)));
  { GLuint fb, t;   // janela escondida pode vir menor que 1920x1080
    glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glGenFramebuffers(1, &fb); glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    glBindTexture(GL_TEXTURE_2D, 0); }
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  for (int i = 0; i < 24; i++) gfx_aquecer();
  assert(gfx_programas_enxutos() == 13);
  arte = textura(512, 288); arteAlta = textura(200, 300);
  falhou |= caso("card", cCard, 1, 64);   // quina: a mistura arredonda alfa 254/255
  falhou |= caso("contem", cContem, 0, 0);
  falhou |= caso("card+veu", cCardVeu, 1, 0);
  falhou |= caso("fundo", cFundo, 1, 0);
  falhou |= caso("fundo tab", cFundoTab, 1, 0);
  falhou |= caso("vitrine", cVitrine, 1, 4);
  falhou |= caso("vitrine lv", cVitrineLeve, 1, 4);   // arredondamento
  falhou |= caso("vitrine rol", cVitrineRola, 2, 0);
  falhou |= caso("duas ini", cDuasIni, 2, 64);   // o caminho velho arredonda duas vezes
  falhou |= caso("duas meio", cDuasMeio, 2, 0);
  falhou |= caso("duas fim", cDuasFim, 2, 0);
  falhou |= caso("empurra dir", cEmpurraDir, 2, 4 * H);   // a coluna da emenda
  falhou |= caso("empurra esq", cEmpurraEsq, 2, 4 * H);
  falhou |= caso("empurra ini", cEmpurraIni, 2, 0);
  falhou |= caso("veu css", cVeuCss, 1, 0);
  falhou |= caso("sombra", cSombra, 1, 64);   // a tabela e de 8 bits
  falhou |= caso("brilho", cBrilho, 1, 0);
  falhou |= caso("arte", cArte, 1, 0);
  falhou |= caso("arte+veu", cArteVeu, 2, 6000);
  falhou |= caso("arte+veu g", cArteVeuGrupo, 2, 0);
  falhou |= caso("janela", cJanela, 3, 6000);   // a franja clara do canto some
  falhou |= caso("radial", cRadial, 2, 0);
  falhou |= caso("radial3", cRadial3, 2, 0);
  falhou |= caso("fundo+veu", cFundoVeu, 2, 0);
  { int antes = gfx_n_fundo_assados;   // assado uma vez, nao por quadro
    for (int i = 0; i < 5; i++) free(pinta(cRadial, 0));
    if (gfx_n_fundo_assados != antes + 1) { puts("FALHOU radial assado por quadro"); falhou = 1; } }
  gfx_encerrar();
  SDL_GL_DeleteContext(c); SDL_DestroyWindow(w); SDL_Quit();
  puts(falhou ? "FALHOU" : "OK programas enxutos");
  return falhou;
}
