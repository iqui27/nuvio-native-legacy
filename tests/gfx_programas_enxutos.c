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
#include "plracao.h"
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
int ajustes_player_foco;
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
int ajustes_player_foco = 0;
static int g_reflexo = 0;
int ajustes_profundidade(void) { return g_reflexo; }
float ajustes_profundidade_brilho(void) { return g_reflexo ? 1.0f : 0.0f; }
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
static void cElevacao(void) {
  // Dois fundos, cada um com arte opaca e com as duas formas de fade.
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 3; j++) {
      GfxRect r = { 100 + i * 960, 60.4f + j * 350, 512, 288 };
      float alfa = j == 1 ? 0.98f : 1.0f;
      gfx_opacidade_grupo = j == 2 ? 0.99f : 1.0f;
      double antes = gfx_fill_modo[GFX_SOMBRA];
      if (gfx_var_desligadas) gfx_vidro_elevacao(r, 1, 1);
      else gfx_vidro_elevacao_sob(r, 1, 1, 14, alfa);
      double area = (gfx_fill_modo[GFX_SOMBRA] - antes) * W * H;
      double esperada = (r.w + 88) * (r.h + 88);
      if (!gfx_var_desligadas && j == 0) esperada -= (r.w - 32) * (r.h - 32);
      assert(fabs(area - esperada) < 1.0);
      card(r, 1, alfa);
    }
  }
  gfx_opacidade_grupo = 1;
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
static void cCardFoco(void) {
  GLint foco, completo;
  float borda = gfx_borda_foco_atual;
  g_reflexo = 1;
  gfx_borda_foco_atual = 1;
  gfx_varre_atual = .4f;
  card((GfxRect){ 101.3f, 80.6f, 420, 236 }, .5f, 1);
  glGetIntegerv(GL_CURRENT_PROGRAM, &foco);
  gfx_varre_atual = 0;
  card((GfxRect){ 700, 90, 684.6f, 385.1f }, 1, .6f);
  gfx_veu_card_por(0.6f, 0.8f);
  card((GfxRect){ 98.2f, 600.7f, 684.6f, 385.1f }, 1, 1);
  gfx_veu_card_limpar();

  // O contain exige o programa completo mesmo com as variantes ligadas.
  gfx_tex_aspect_atual = 2.0f / 3.0f;
  gfx_rect((GfxRect){ 1400, 600, 420, 236 }, arteAlta, GFX_CARD, 1, 0, 0, .06f, 0, 0, 0, 1);
  glGetIntegerv(GL_CURRENT_PROGRAM, &completo);
  assert((foco == completo) == (gfx_var_desligadas != 0));
  gfx_tex_aspect_atual = 0;
  gfx_borda_foco_atual = borda;
  g_reflexo = 0;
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

// Paineis e luzes com tintas diferentes: canto arredondado (Dock, menus), eixo deitado,
// degrau seco e a luz translucida da Home.
static void canto(void) {
  const float p3[3] = { 0, .22f, 1 }, p4[4] = { .1f, .35f, .6f, .95f };
  const unsigned solido[3] = { 0x1A1B1FFFu, 0x131417FFu, 0x0F1012FFu };
  const unsigned cores[4] = { 0xD93FB5E6u, 0x4460D0A0u, 0x20C0A060u, 0x0A0A0D00u };
  gfx_degrade((GfxRect){ 1104, 24, 792, 1032 }, 36, 0, 3, p3, solido);
  gfx_degrade((GfxRect){ 40, 40, 700, 300 }, 48, 1, 4, p4, cores);
  gfx_degrade((GfxRect){ 40, 400, 500, 96 }, 48, 0, 4, p4, cores);
  gfx_degrade((GfxRect){ 40, 560, 900, 420 }, 0, 0, 4, p4, cores);
  gfx_degrade((GfxRect){ 600, 400, 96, 96 }, 48, 0, 1, p3, solido);
}
static void cCanto(void)     { canto(); }
static void cCantoLeve(void) { gfx_definir_efeitos_leves(1); canto(); gfx_definir_efeitos_leves(0); }
static void luzHome(void) {
  const float pos[3] = { 0, .58f, 1 }, halo[2] = { 0, 1 };
  const unsigned cor[3] = { 0x7A4A3049u, 0x2C1E3A66u, 0x0B0C0E00u }, corHalo[2] = { 0xC93C8740u, 0xC93C8700u };
  gfx_degrade_radial((GfxRect){ 0, 0, W, H }, .08f, .93f, .625f, .61f, 3, pos, cor);
  gfx_degrade_radial((GfxRect){ 1200, 200, 320, 320 }, .5f, .5f, .5f, .5f, 2, halo, corHalo);
}
static void cLuzHome(void)     { luzHome(); }
static void cLuzHomeLeve(void) { gfx_definir_efeitos_leves(1); luzHome(); gfx_definir_efeitos_leves(0); }

// Os veus e a luz da Home (homeluz_fundo): numa passada, e na passada da arte.
static float gLuz = 1; static int gJunta, gJuntou;
static void veuLuz(void) {
  static const GfxVeuLuz d = { { 0, .30f, .56f, .80f }, { .961f, .722f, .141f, 0 }, { .32f, .60f, .86f, 1 }, { 0, .271f, .855f, 1 },
                               .08f, .93f, .625f, .61f, .58f, .286f, .4f };
  static const float base[3] = { .063f, .047f, .027f }, luz[3] = { .478f, .290f, .125f }, sombra[3] = { .173f, .118f, .227f };
  const GfxRect r = { 0, 0, W, H };
  unsigned lado[4], pe[4], cor[3]; const float pos[3] = { 0, d.meio, 1 };
#define TINTA(c, a) ((unsigned)(c[0] * 255 + .5f) << 24 | (unsigned)(c[1] * 255 + .5f) << 16 | (unsigned)(c[2] * 255 + .5f) << 8 | (unsigned)((a) * gLuz * 255 + .5f))
  if (gJunta) gfx_n_rect = 0;   // a passada unica so vale no primeiro desenho do quadro
  cFundo();
  if (gJunta) gfx_veu_luz_juntar(&d, base, luz, sombra, gLuz);
  gfx_arte_cover(r, arte, 16.0f / 9.0f, 0, 0, gLuz);
  gJuntou = gfx_veu_luz_juntou();
  if (gJuntou || gfx_veu_luz(r, &d, base, luz, sombra, gLuz)) return;
  for (int i = 0; i < 4; i++) { lado[i] = TINTA(base, d.ax[i]); pe[i] = TINTA(base, d.ay[i]); }
  cor[0] = TINTA(luz, d.aCentro); cor[1] = TINTA(sombra, d.aMeio); cor[2] = TINTA(base, 0);
  gfx_degrade_par(r, 0, 4, d.px, lado, 4, d.py, pe);
  gfx_degrade_radial(r, d.cx, d.cy, d.rx, d.ry, 3, pos, cor);
}
static void cVeuLuz(void)      { veuLuz(); }
static void cVeuLuzMeio(void)  { gLuz = .5f; veuLuz(); gLuz = 1; }
static void cVeuLuzJunto(void) { gJunta = 1; veuLuz(); gJunta = 0; }
static void cVeuLuzJuntoMeio(void) { gLuz = .5f; gJunta = 1; veuLuz(); gJunta = 0; gLuz = 1; }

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

// Os veus de leitura do player: rampas de uma tinta so, em pe e deitada.
static void rampas(void) {
  const float px[3] = { .2f, .5f, .9f };
  const unsigned cx[3] = { 0x0A0A0DA6u, 0x0A0A0D6Bu, 0x0A0A0D00u };
  plrVeuBase(W, H, 540, 0, .45f, .55f, .85f);
  gfx_degrade((GfxRect){ 0, 0, 1700, 500 }, 0, 1, 3, px, cx);
}
static void cRampas(void)     { rampas(); }
static void cRampasLeve(void) { gfx_definir_efeitos_leves(1); rampas(); gfx_definir_efeitos_leves(0); }
static void cRampasTela(void) { plrVeuBase(W, H, 520, .3f, .45f, .55f, .85f); }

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

// A PAUSA SOBRE O FURO DO VIDEO. O que a pessoa ve e cor + (1 - alfa) * video: a
// passada unica contra as tres de antes e contra a conta exata, por nivel da fusao.
static float gPausa, gPainel, gEsc = 1; static int gDireita;   // gEsc = Tamanho da interface
static void cPausa(void) {
  float amb = gPausa > 0 ? 1 - gPainel / gPausa : 0;
  float ant = gfx_escala_entrar();
  plrVeuPausa(W / gEsc, H / gEsc, 520 - 120 * amb, GFX_TOK_A(NV_C_VEU_TELA_SOLIDO) * gPainel, .45f + .1f * amb, gPausa, gPainel, gDireita);
  gfx_escala_sair(ant);
}
static unsigned char *pintaFuro(unsigned desligadas, double *ms, double *fill) {
  unsigned char *b = malloc(W * H * 4);
  Uint64 t0;
  assert(b);
  gfx_var_desligadas = desligadas;
  gfx_novo_quadro();
  glClearColor(1, 1, 1, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_furo((GfxRect){ 0, 0, W, H });
  glFinish();
  gfx_fill_gpu = 0;
  t0 = SDL_GetPerformanceCounter();
  cPausa();
  glFinish();
  *ms = (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
  *fill = gfx_fill_gpu;
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, b);
  return b;
}
static void exato(int x, int y, double *cor, double *alfa) {   // cor = tinta 8/255 ja multiplicada
  float pos[3]; unsigned cv[3];
  float amb = gPausa > 0 ? 1 - gPainel / gPausa : 0, fy = (y + .5f) / H, dy = H / gEsc - 1080, g = gfx_opacidade_grupo;
  const double r[2][6] = { { -560, 260 + dy, 1570, 680, .45, .68 }, { 560, 285 + dy, 1744, 640, .35, .62 } };
  double a, c = 0;
  plrVeuParadas(W / gEsc, H / gEsc, 520 - 120 * amb, GFX_TOK_A(NV_C_VEU_TELA_SOLIDO) * gPainel, .45f + .1f * amb, .55f * gPausa, .85f * gPausa, pos, cv);
  a = fy <= pos[0] ? cv[0] : fy <= pos[1] ? cv[0] + ((double)cv[1] - cv[0]) * (fy - pos[0]) / (pos[1] - pos[0])
      : cv[1] + ((double)cv[2] - cv[1]) * (fy - pos[1]) / (pos[2] - pos[1]);
  a *= g / 255;
  for (int i = 0; i < 1 + gDireita && gPainel > .004f; i++) {
    double u = ((x + .5) / gEsc - r[i][0]) / r[i][2] * 2 - 1, v = ((y + .5) / gEsc - r[i][1]) / r[i][3] * 2 - 1, t = sqrt(u * u + v * v);
    double e, k, e0 = (int)(166 * gPainel) / 255.0, e1 = (int)(107 * gPainel) / 255.0;
    if (t >= 1) continue;
    if (t < r[i][4]) e = e0, k = 1;
    else if (t < r[i][5]) k = 1 - (t - r[i][4]) / (r[i][5] - r[i][4]), e = e1 + (e0 - e1) * k;
    else k = (t - r[i][5]) / (1 - r[i][5]), e = e1 * (1 - k);
    e *= g;
    c = c * (1 - e) + k * e; a = a + e - a * e;
  }
  *cor = c * 8; *alfa = a;
}
static int pausa(float a, float painel, int direita, int leve, int dither) {
  static double soma[3][H / 8][W / 8];
  unsigned char *v[2];
  double ms[2], fill[2], piorExato[2] = { 0, 0 }, piorMedia[2] = { 0, 0 };
  int pior = 0, piorA = 0, falhou, longe = 0, video[2] = { 255, 128 };
  gPausa = a; gPainel = painel; gDireita = direita; g_dither = (float)dither;
  gfx_definir_efeitos_leves(leve);
  v[0] = pintaFuro(~0u, &ms[0], &fill[0]); v[1] = pintaFuro(0, &ms[1], &fill[1]);
  memset(soma, 0, sizeof soma);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      const unsigned char *p[2] = { v[0] + ((H - 1 - y) * W + x) * 4, v[1] + ((H - 1 - y) * W + x) * 4 };
      double c, al;
      exato(x, y, &c, &al);
      for (int k = 0; k < 2; k++) {
        double tela[2];
        for (int i = 0; i < 2; i++) tela[i] = p[i][0] + (255 - p[i][3]) / 255.0 * video[k];
        for (int i = 0; i < 2; i++) piorExato[i] = fmax(piorExato[i], fabs(tela[i] - (c + (1 - al) * video[k])));
        if (!k) { soma[2][y / 8][x / 8] += c + (1 - al) * 255; for (int i = 0; i < 2; i++) soma[i][y / 8][x / 8] += tela[i]; }
        pior = (int)fmax(pior, ceil(fabs(tela[0] - tela[1]) - .01));
        longe += !k && fabs(tela[0] - tela[1]) > 2.01;
      }
      piorA = (int)fmax(piorA, abs(p[0][3] - p[1][3]));
      for (int i = 0; i < 3; i++) pior = (int)fmax(pior, abs(p[0][i] - p[1][i]));
    }
  for (int i = 0; i < 2; i++)
    for (int y = 0; y < H / 8; y++)
      for (int x = 0; x < W / 8; x++) piorMedia[i] = fmax(piorMedia[i], fabs(soma[i][y][x] - soma[2][y][x]) / 64);
  // A media de 8x8 e o que o olho junta: faixa de 8 bits sem pontilhado aparece ali.
  // As tres passadas somam tres pontilhados: num ponto solto elas fogem da conta exata
  // ate 4 niveis, a unica no maximo 2,25. Por isso o limite e contra a conta exata.
  // A media 8x8 sem dither tolera 1,25: as camadas sobrepostas (veu cheio +
  // elipses) misturam em ponto fixo na GPU e o arredondamento de cada mistura
  // e sistematico — nao cancela na media. Medido igual nas duas plataformas
  // em a=0.40 (a alfa com as piores fracoes das paradas): 1,15 no macOS e
  // 1,10 no Mesa, sempre na passada unica. 1,25 cobre com folga e segue
  // apertado: a renderizacao certa fica em 0,5-0,75. O exato e o dither nao
  // se movem.
  falhou = piorExato[1] > (dither ? 2.25 : 1.9) || (dither && piorExato[1] > piorExato[0]) || piorMedia[1] > (dither ? .85 : 1.25) ||
           longe > W * H / 50 || fill[1] > 1.001 || fill[0] < 1.3;
  printf("%s pausa a=%.2f ficha=%.2f dir=%d leve=%d dither=%d esc=%.1f grupo=%.1f | contra as tres: pior=%d alfa=%d >2: %.3f%% | exato %.2f -> %.2f | media 8x8 %.2f -> %.2f | telas %.2f -> %.2f | %.1f -> %.1f ms\n",
         falhou ? "FALHOU" : "ok", a, painel, direita, leve, dither, gEsc, gfx_opacidade_grupo, pior, piorA, longe * 100.0 / (W * H), piorExato[0], piorExato[1],
         piorMedia[0], piorMedia[1], fill[0], fill[1], ms[0], ms[1]);
  gfx_definir_efeitos_leves(0);
  free(v[0]); free(v[1]);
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
  for (int i = 0; i < 40; i++) gfx_aquecer();   // cobre a folha pronta e o degrade da aba
  assert(gfx_programas_enxutos() == 20);
  gfx_definir_efeitos_leves(1);   // o par do pontilhado leve so e montado onde ele vale
  for (int i = 0; i < 4; i++) gfx_aquecer();
  assert(gfx_programas_enxutos() == 23);   // os tres pares leves, com a folha pronta e o degrade da aba
  { static const float nivel[] = { .02f, .1f, .25f, .4f, .5f, .6f, .75f, .9f, 1 };
    for (int leve = 1; leve >= 0; leve--) {
      if (!leve) { gfx_definir_efeitos_leves(0); gfx_aquecer(); }
      for (int d = 0; d < 2; d++)
        for (unsigned i = 0; i < sizeof nivel / sizeof *nivel; i++) falhou |= pausa(nivel[i], nivel[i], i & 1 || nivel[i] == 1, leve, d);
      falhou |= pausa(1, 1, 0, leve, 1);
      falhou |= pausa(1, .6f, 1, leve, 1);   // indo para a tela ambiente
      falhou |= pausa(1, .15f, 1, leve, 1);
      gfx_opacidade_grupo = .5f; falhou |= pausa(1, 1, 1, leve, 1); gfx_opacidade_grupo = 1;
      gEsc = 1.2f; gfx_escala_ui_definir(gEsc); falhou |= pausa(1, 1, 1, leve, 1); falhou |= pausa(.5f, .5f, 1, leve, 1);
      gEsc = 1; gfx_escala_ui_definir(gEsc);
    } }
  arte = textura(512, 288); arteAlta = textura(200, 300);
  falhou |= caso("elevacao", cElevacao, 1, 0);
  falhou |= caso("card", cCard, 1, 64);   // quina: a mistura arredonda alfa 254/255
  falhou |= caso("contem", cContem, 0, 0);
  falhou |= caso("card+veu", cCardVeu, 1, 0);
  falhou |= caso("card foco", cCardFoco, 1, 64);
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
  falhou |= caso("rampas", cRampas, 1, 0);
  falhou |= caso("rampas lv", cRampasLeve, 1, 0);
  falhou |= caso("rampas tela", cRampasTela, 1, 0);
  falhou |= caso("sombra", cSombra, 1, 64);   // a tabela e de 8 bits
  falhou |= caso("brilho", cBrilho, 1, 0);
  falhou |= caso("arte", cArte, 1, 0);
  falhou |= caso("arte+veu", cArteVeu, 2, 6000);
  falhou |= caso("arte+veu g", cArteVeuGrupo, 2, 0);
  falhou |= caso("janela", cJanela, 3, 6000);   // a franja clara do canto some
  falhou |= caso("radial", cRadial, 2, 0);
  falhou |= caso("radial3", cRadial3, 2, 0);
  falhou |= caso("fundo+veu", cFundoVeu, 2, 0);
  falhou |= caso("canto", cCanto, 1, 0);
  falhou |= caso("canto lv", cCantoLeve, 1, 0);
  falhou |= caso("luz home", cLuzHome, 1, 0);
  falhou |= caso("luz home lv", cLuzHomeLeve, 1, 0);
  // As passadas separadas arredondam a 8 bits tres vezes; esta, uma: um ponto solto foge 3.
  falhou |= caso("veu luz", cVeuLuz, 2, 400);
  falhou |= caso("veu luz .5", cVeuLuzMeio, 2, 400);
  falhou |= caso("veu luz arte", cVeuLuzJunto, 2, 400);
  if (!gJuntou) { puts("FALHOU a luz nao saiu na passada da arte"); falhou = 1; }
  falhou |= caso("veu luz a .5", cVeuLuzJuntoMeio, 2, 400);
  { int antes = gfx_n_fundo_assados;   // assado uma vez, nao por quadro
    for (int i = 0; i < 5; i++) free(pinta(cRadial, 0));
    if (gfx_n_fundo_assados != antes + 1) { puts("FALHOU radial assado por quadro"); falhou = 1; } }
  gfx_encerrar();
  SDL_GL_DeleteContext(c); SDL_DestroyWindow(w); SDL_Quit();
  puts(falhou ? "FALHOU" : "OK programas enxutos");
  return falhou;
}
