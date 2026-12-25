// Pecas do player no Glass UI — ver plrui.h.
#include "plrui.h"
#include "ajustes.h"
#include "esmaecer.h"
#include "anim.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static float raioDe(GfxRect r, float px) {
  float m = r.h > 1.0f ? r.h : 1.0f, f = px / m;
  return f > 0.5f ? 0.5f : f;
}

void plrui_material(GfxRect r, float raioPx, int modal, float a) {
  plrui_material_s(r, raioPx, modal, a, 0);
}

void plrui_material_plano(GfxRect r, float raioPx, float a) {
  int previous = gfx_vidro_sem_aro;
  gfx_vidro_sem_aro = 1;
  plrui_material(r, raioPx, 0, a);
  gfx_vidro_sem_aro = previous;
}

void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra) {
  float raio = raioDe(r, raioPx);
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (ajustes_vidro()) {
    if (!semSombra) gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
    if (layout_tv_ativo()) gfx_material_tv(r, raio, modal ? GFX_MAT_MODAL : GFX_MAT_ILHA, a);
    else gfx_vidro_material(r, raio, modal ? GFX_VIDRO_DENS_MODAL : GFX_VIDRO_DENS, a);
  } else {
    if (!semSombra) gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raio * r.h, a);
    if (layout_tv_ativo()) gfx_material_tv(r, raio, modal ? GFX_MAT_MODAL : GFX_MAT_ILHA, a);
    else gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, a);
  }
}

void plrui_cartao(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (!ajustes_vidro()) { plrui_material(r, raioPx, 1, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
  if (layout_tv_ativo()) gfx_material_tv(r, raio, GFX_MAT_ILHA, a);
  else gfx_vidro_material(r, raio, GFX_VIDRO_DENS, a);
}

static unsigned claraHdr(float c, float a) {
  float r = c, g = c + (c < 1.0f ? 0.008f : 0.0f), b = c + (c < 1.0f ? 0.023f : 0.0f);
  // gfx_degrade nao passa pelo fator de HDR (esmaecer.h): sem isto o foco sairia a 100% em Dolby Vision.
  if (gfx_hdr_ui < 0.999f) esmaecer_cor_hdr(gfx_hdr_ui, &r, &g, &b, &a);
  return ((unsigned)(r * 255.0f) << 24) | ((unsigned)(g * 255.0f) << 16) | ((unsigned)(b * 255.0f) << 8) | (unsigned)(anim_clamp(a, 0, 1) * 255.0f);
}
void plrui_superficie(GfxRect r, float raioPx, float c0, float a0, float c1, float a1) {
  static const float p[] = { 0.0f, 1.0f };
  unsigned c[2] = { claraHdr(c0, a0), claraHdr(c1, a1) };
  gfx_degrade(r, raioPx, 0, 2, p, c);
}
void plrui_amostra(GfxRect r, float raioPx, unsigned rgb, float a) {
  static const float p[] = { 0.0f, 1.0f };
  float R = (float)((rgb >> 16) & 255) / 255.0f, G = (float)((rgb >> 8) & 255) / 255.0f, B = (float)(rgb & 255) / 255.0f, A = a;
  unsigned c[2];
  if (gfx_hdr_ui < 0.999f) esmaecer_cor_hdr(gfx_hdr_ui, &R, &G, &B, &A);
  c[0] = c[1] = ((unsigned)(R * 255.0f + .5f) << 24) | ((unsigned)(G * 255.0f + .5f) << 16) | ((unsigned)(B * 255.0f + .5f) << 8) | (unsigned)(anim_clamp(A, 0, 1) * 255.0f);
  gfx_degrade(r, raioPx, 0, 2, p, c);
}
void plrui_foco_claro(GfxRect r, float raioPx, float a) {
  if (a <= 0.002f) return;
  gfx_sombra_caixa(r, raioPx, 0, 12, 30, (unsigned)(0.42f * a * 255.0f));
  plrui_superficie(r, raioPx, 1.0f, a, 0.925f, a);
}
void plrui_foco_cinza(GfxRect r, float raioPx, float a) {
  if (a <= 0.002f) return;
  gfx_sombra_caixa(r, raioPx, 0, 14, 32, (unsigned)(0.45f * a * 255.0f));
  { static const float p[] = { 0.0f, 1.0f }, C[2][3] = { { 83, 85, 91 }, { 67, 69, 73 } };   // #53555B -> #434549
    unsigned c[2];
    for (int i = 0; i < 2; i++) {
      float R = C[i][0] / 255.0f, G = C[i][1] / 255.0f, B = C[i][2] / 255.0f, A = a;
      if (gfx_hdr_ui < 0.999f) esmaecer_cor_hdr(gfx_hdr_ui, &R, &G, &B, &A);
      c[i] = ((unsigned)(R * 255.0f + .5f) << 24) | ((unsigned)(G * 255.0f + .5f) << 16) | ((unsigned)(B * 255.0f + .5f) << 8) | (unsigned)(anim_clamp(A, 0, 1) * 255.0f);
    }
    gfx_degrade(r, raioPx, 0, 2, p, c); }
}

static float sobreOpac = 1.0f;   // a opacidade de fora do bloco aberto
PlruiSobre plrui_sobre_ini(int on) {
  PlruiSobre ant = { gfx_sobre_claro, gfx_opacidade_grupo };
  gfx_sobre_claro = on ? ajustes_player_foco : 0;
  sobreOpac = gfx_opacidade_grupo;
  if (ajustes_player_foco == 2) gfx_opacidade_grupo *= PLRUI_APAGADO;
  return ant;
}
void plrui_sobre_fim(PlruiSobre *ant) {
  if (ajustes_player_foco == 2) gfx_sem_transformar();
  gfx_sobre_claro = ant->tinta; gfx_opacidade_grupo = ant->opac;
}
// 16 px de cada lado, no maximo 6%: a linha larga nao encosta na borda da folha.
void plrui_cresce(GfxRect r, float f) {
  float s = r.w > 1.0f ? fminf(32.0f / r.w, 0.06f) : 0.0f;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.0f + s * f, 0, 0);
}
void plrui_foco_lista_f(GfxRect r, float raioPx, float a, float f) {
  if (ajustes_player_foco == 1) plrui_foco_claro(r, raioPx, a);
  else if (ajustes_player_foco == 2) {
    gfx_opacidade_grupo = sobreOpac * (PLRUI_APAGADO + (1.0f - PLRUI_APAGADO) * anim_clamp(f, 0, 1));
    plrui_cresce(r, f);
  } else plrui_linha_foco(r, raioPx, a);
}
void plrui_foco_lista(GfxRect r, float raioPx, float a) {
  // Uma mola so: a lista que muda de linha pula mais de meia altura; rolar anda menos que isso por quadro.
  static struct { float x, y, f, v; Uint32 t; } m;
  Uint32 t = SDL_GetTicks();
  if (ajustes_player_foco == 2) {
    float dt = (float)(t - m.t) / 1000.0f;
    if (t - m.t > 200 || fabsf(r.y - m.y) > r.h * 0.5f || fabsf(r.x - m.x) > 60.0f) { m.f = m.v = 0.0f; dt = 0.016f; }
    if (dt > 0.05f) dt = 0.05f;
    if (dt > 0.0f) anim_mola_exata(&m.f, &m.v, 1.0f, dt, 22.0f, 0.72f);
    m.x = r.x; m.y = r.y; m.t = t;
  }
  plrui_foco_lista_f(r, raioPx, a, m.f);
}
int plrui_tinta_video(void) { return ajustes_player_foco ? PLRUI_TINTA_CLARO : ajustes_tinta_foco(); }

void plrui_linha_foco(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (a <= 0.002f) return;
  if (ajustes_player_foco) { gfx_foco_pintar(r, raio, 1.0f, a); return; }
  if (layout_tv_ativo()) { plrui_foco_cinza(r, raio * r.h, a); return; }
  if (gfx_foco_placa(r, raio, 1.0f, a)) return;
  gfx_vidro_foco(r, raio, 1.0f, a);
}

static void pilulaFoco(GfxRect r, float a, int video);
void plrui_pilula_foco(GfxRect r, float a) {
  pilulaFoco(r, a, 0);
}
void plrui_pilula_foco_video(GfxRect r, float a) {
  pilulaFoco(r, a, 1);
}
static void pilulaFoco(GfxRect r, float a, int video) {
  float ar, ag, ab;
  if (a <= 0.002f) return;
  if (layout_tv_ativo()) {
    // Direto sobre o video, sempre Claro: so o tamanho nao avisa na cena.
    if (ajustes_player_foco == 2 && !video)   // Discreto: o mesmo vidro do botao, um pouco maior e mais cheio
      gfx_cor((GfxRect){ r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f }, 0.5f, 1, 1, 1, 0.17f * a);
    else if (ajustes_player_foco) plrui_foco_claro(r, r.h * 0.5f, a);
    else gfx_material_tv(r, 0.5f, GFX_MAT_FOCO, a);
    return;
  }
  ajustes_acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 22.0f, r.y - 4.0f, r.w + 44.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, ar, ag, ab, 0.42f * a);
  if (video && !ajustes_vidro())
    gfx_cor(r, 0.5f, ar, ag, ab, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  else gfx_cor(r, 0.5f, ar, ag, ab, a);
}

void plrui_botao_repouso(GfxRect r, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, 0.5f, GFX_MAT_CONTROLE, a); return; }
  if (ajustes_vidro()) { gfx_vidro_painel(r, 0.5f, 0.55f, a); return; }
  gfx_cor(r, 0.5f, 0.141f, 0.149f, 0.173f, a);
}

void plrui_botao_repouso_video(GfxRect r, float a) {
  if (ajustes_vidro()) plrui_botao_repouso(r, a);
  else plrui_disco_osd(r, a);
}

void plrui_material_video(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (!layout_tv_ativo()) {
    if (ajustes_vidro()) { plrui_material(r, raioPx, 0, a); return; }
    gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raio * r.h, a);
    gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
    return;
  }
  if (!ajustes_vidro())
    gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raio * r.h, a);
  else
    gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
  gfx_material_tv(r, raio, GFX_MAT_ILHA, a);
}

void plrui_disco_osd(GfxRect r, float a) {
  if (layout_tv_ativo()) { gfx_material_tv(r, 0.5f, GFX_MAT_CONTROLE, a); return; }
  if (ajustes_vidro()) { gfx_vidro_material(r, 0.5f, 0.52f, a); return; }
  gfx_cor(r, 0.5f, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  gfx_anel(r, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
}

int plrui_tinta(void) { return ajustes_tinta_foco(); }

void plrui_decimal(char *s) {
  idioma_decimal_texto(s, ajustes_idioma());
}

#define BT_H     60.0f
#define BT_PAD   28.0f
#define BT_ICONE 22.0f
#define BT_VAO   12.0f
float plrui_botao_largura(const char *rotulo, const char *icone) {
  float w = (float)txt_largura(TXT_G21B, i18n(rotulo)) + BT_PAD * 2.0f;
  if (icone) w += BT_ICONE + BT_VAO;
  return w;
}
static float botao(float x, float y, const char *rotulo, const char *icone, float foco, float a, int video) {
  float w = plrui_botao_largura(rotulo, icone);
  GfxRect r = { x, y, w, BT_H };
  int c = 225;
  float f = anim_clamp(foco, 0.0f, 1.0f), tx = x + BT_PAD;
  // O FOCO E UMA MOLA, nao um limiar: quem chama ja anima o 0..1 (ilha.c,
  // reacao.c) e os que ainda passam 0/1 cravado simplesmente param nos extremos.
  // Repouso esvai enquanto a pilula do acento cresce; o TEXTO rasterizado nao
  // pode trocar de cor a cada passo (cache), entao a tinta troca no ponto medio.
  if (f > 0.005f) {
    if (video) plrui_pilula_foco_video(r, a * f);
    else plrui_pilula_foco(r, a * f);
  }
  if (f < 0.995f) {
    if (video) plrui_botao_repouso_video(r, a * (1.0f - f));
    else plrui_botao_repouso(r, a * (1.0f - f));
  }
  if (f > 0.5f) c = video ? plrui_tinta_video() : plrui_tinta();
  if (icone) {
    float k = c / 255.0f;
    gfx_icone((GfxRect){ tx, y + (BT_H - BT_ICONE) * 0.5f, BT_ICONE, BT_ICONE }, icone, k, k, k, a);
    tx += BT_ICONE + BT_VAO;
  }
  { TxtLinha l = txt_linha(TXT_G21B, rotulo, c, c, c, 255);
    txt_desenhar_alpha(l, tx, y + (BT_H - (float)l.h) * 0.5f, a); }
  return w;
}

float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 0);
}
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 1);
}

float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  char up[200];
  idioma_maiusc(up, sizeof up, i18n(s));
  if (x < 0.0f) return txt_tracking(TXT_MINI, up, r, g, b, -1.0f, y, 0.0f, 2.1f);
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 2.1f);
}

#define KBD_H   30.0f
static float dicas(const char *const *teclas, const char *const *rotulos, int n,
                   float x, float yc, int alinhaDir, float a, int video) {
#ifdef NV_DESKTOP_UI
  (void)teclas; (void)rotulos; (void)n; (void)x; (void)yc;
  (void)alinhaDir; (void)a; (void)video;
  return 0;
#endif
  float tot = 0.0f, xx;
  int i, pass;
  for (pass = 0; pass < 2; pass++) {
    xx = pass == 0 ? 0.0f : (alinhaDir ? x - tot : x);
    for (i = 0; i < n; i++) {
      TxtLinha k = txt_linha(TXT_G14B, teclas[i], 209, 207, 204, 255);
      TxtLinha l = txt_linha(TXT_ILHA_APOIO, rotulos[i], 128, 128, 126, 255);
      float kw = (float)k.w + 18.0f;
      if (kw < 34.0f) kw = 34.0f;
      if (pass == 1 && x >= 0.0f) {
        GfxRect kr = { xx, yc - KBD_H * 0.5f, kw, KBD_H };
        if (ajustes_vidro()) gfx_cor(kr, 0.5f, 1, 1, 1, 0.09f * a);
        else if (video) gfx_cor(kr, 0.5f, 0.082f, 0.086f, 0.102f,
                                (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
        else gfx_cor(kr, 0.5f, 0.141f, 0.149f, 0.173f, a);
        txt_desenhar_alpha(k, xx + (kw - (float)k.w) * 0.5f, yc - (float)k.h * 0.5f, a);
        txt_desenhar_alpha(l, xx + kw + 9.0f, yc - (float)l.h * 0.5f, a);
      }
      xx += kw + 9.0f + (float)l.w + (i + 1 < n ? 22.0f : 0.0f);
    }
    if (pass == 0) tot = xx;
  }
  return tot;
}

float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a) {
  if (layout_desktop_ativo()) return 0;
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 0);
}
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a) {
  if (layout_desktop_ativo()) return 0;
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 1);
}

#define SEG_PAD  5.0f
#define SEG_VAO  4.0f
#define SEG_IH  44.0f
// A PILULA DE FOCO ENTRE OS CHIPS, na posicao fracionaria `sel`: desliza de
// chip em chip em vez de acender no lugar. Pura (sem desenho), com teste em
// tests/animacoes205.c; `sel` < 0 = nada selecionado/focado.
static GfxRect segPilulaRect(const float *w, int n, float sel, float x, float y) {
  float xs[8], xx = x + SEG_PAD;
  int i, lo, hi;
  float t;
  if (n <= 0 || sel < 0.0f) return (GfxRect){ 0, 0, 0, 0 };
  if (sel > (float)(n - 1)) sel = (float)(n - 1);
  lo = (int)floorf(sel); hi = lo + 1;
  t = sel - (float)lo;
  if (hi > n - 1) { hi = n - 1; lo = n - 1; t = 0.0f; }
  for (i = 0; i < n; i++) { xs[i] = xx; xx += w[i] + SEG_VAO; }
  { GfxRect r = { anim_mistura(xs[lo], xs[hi], t), y + SEG_PAD,
                  anim_mistura(w[lo], w[hi], t), SEG_IH };
    return r; }
}
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a) {
  return plrui_seg_ex(rotulos, contagem, n, -1, sel, ed, x, y, a, 0);
}
static float segTexto(const char *const *rotulos, const char *const *contagem, int n, int escolhido,
                      float sel, float ed, float x, float y, float a, int leve, float alvo);
float plrui_seg_ex(const char *const *rotulos, const int *contagem, int n, int escolhido,
                   float sel, float ed, float x, float y, float a, int leve) {
  char b[8][16];
  const char *c[8];
  if (n > 8) n = 8;
  for (int i = 0; i < n; i++) {
    c[i] = contagem && contagem[i] >= 0 ? b[i] : NULL;
    if (c[i]) snprintf(b[i], sizeof b[i], "%d", contagem[i]);
  }
  return segTexto(rotulos, c, n, escolhido, sel, ed, x, y, a, leve, 0.0f);
}
float plrui_seg_largura(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                        float x, float y, float a, float largura) {
  char b[8][16];
  const char *c[8];
  if (n > 8) n = 8;
  for (int i = 0; i < n; i++) {
    c[i] = contagem && contagem[i] >= 0 ? b[i] : NULL;
    if (c[i]) snprintf(b[i], sizeof b[i], "%d", contagem[i]);
  }
  return segTexto(rotulos, c, n, -1, sel, ed, x, y, a, 0, largura);
}
float plrui_seg_txt(const char *const *rotulos, const char *const *contagem, int n, float sel,
                    float ed, float x, float y, float a) {
  return segTexto(rotulos, contagem, n, -1, sel, ed, x, y, a, 0, 0.0f);
}
static float segTexto(const char *const *rotulos, const char *const *contagem, int n, int escolhido,
                      float sel, float ed, float x, float y, float a, int leve, float alvo) {
  float w[8], cw[8], tot = SEG_PAD * 2.0f, xx;
  float pad = leve ? 22.0f : 20.0f, gap = leve ? 10.0f : 9.0f;
  float ih = leve ? 48.0f : SEG_IH;
  TxtLinha t[8], c[8];
  float ta[8];
  int i, vid = ajustes_vidro(), tinta = plrui_tinta();
  // `sel` e `ed` podem ser FRACIONARIOS: quem chama anima (mola) e a pilula
  // desliza/esmaece entre os chips em vez de saltar. Inteiros cravados
  // continuam desenhando exatamente como antes.
  float pos = sel, fEd = anim_clamp(ed, 0.0f, 1.0f);
  int selI = pos < 0.0f ? -1 : (int)(pos + 0.5f);
  // `escolhido` >= 0: the chosen item is not the focused one (Library tabs:
  // arrows move focus, OK chooses). -1 = the same item, as the player sheets.
  int ch = escolhido >= 0 ? escolhido : selI;
  if (n > 8) n = 8;
  for (i = 0; i < n; i++) {
    int s = i == ch, f = i == selI && fEd > 0.5f;
    int cor = f ? tinta : 243;
    // Dim by draw alpha: the text cache key ignores alpha.
    t[i] = txt_linha(leve ? TXT_AJ_SEG : TXT_ILHA_SEG, rotulos[i], cor, cor, cor, 255);
    ta[i] = f || s ? 1.0f : 140 / 255.0f;
    memset(&c[i], 0, sizeof c[i]);
    w[i] = (float)t[i].w + pad * 2.0f;
    if (contagem && contagem[i] && contagem[i][0]) {
      int cc = f ? tinta : 243;
      c[i] = txt_linha(TXT_ILHA_NUM, contagem[i], cc, cc, cc, 255);
      w[i] += gap + (float)c[i].w;
    }
    tot += w[i] + (i ? SEG_VAO : 0.0f);
  }
  for (i = 0; i < n; i++) cw[i] = w[i] - pad * 2.0f;   /* the text and number alone */
  /* A target width: the room left goes to the chips evenly, their text kept
   * centered (owner 17/11: the language bar scrolled right left an empty strip
   * though more languages followed). */
  if (alvo > tot && n > 0) {
    float extra = (alvo - tot) / (float)n;
    for (i = 0; i < n; i++) w[i] += extra;
    tot = alvo;
  }
  if (x < 0.0f) return tot;
  { GfxRect tr = { x, y, tot, ih + SEG_PAD * 2.0f };
    // `leve`: the rimless .seg track of the 2.1 mocks (white .06 over glass).
    if (vid && leve) gfx_cor(tr, 0.5f, 1, 1, 1, 0.06f * a);
    else if (vid) gfx_vidro_painel_sem_aro(tr, 0.5f, GFX_VIDRO_DENS, a);
    else gfx_cor(tr, 0.5f, 0.114f, 0.118f, 0.137f, a); }
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    GfxRect ir = { xx, y + SEG_PAD, w[i], ih };
    // A pilula de foco desliza entre os chips (posicao fracionaria) e esmaece
    // ao entrar/sair do segmentado; o realce de SELECAO fica no chip inteiro.
    if (i == ch && ch != selI) {
      if (vid) gfx_cor(ir, 0.5f, 1, 1, 1, 0.14f * a);
      else gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, a);
    } else if (i == selI) {
      if (fEd < 0.5f) {
        if (vid) gfx_cor(ir, 0.5f, 1, 1, 1, 0.14f * a);
        else gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, a);
      } else if (fEd < 0.995f) {
        if (vid) gfx_cor(ir, 0.5f, 1, 1, 1, 0.14f * (1.0f - fEd) * a);
        else gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, (1.0f - fEd) * a);
      }
    }
    xx += w[i] + SEG_VAO;
  }
  // Pilula antes do texto: o acento nao pode cobrir os rotulos durante a mola.
  if (fEd > 0.005f && selI >= 0) {
    GfxRect pill = segPilulaRect(w, n, pos, x, y);
    pill.h = ih;
    plrui_pilula_foco(pill, a * fEd);
  }
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    float yb = y + SEG_PAD + (ih - (float)t[i].h) * 0.5f, tx = xx + (w[i] - cw[i]) * 0.5f;
    txt_desenhar_alpha(t[i], tx, yb, a * ta[i]);
    if (c[i].w) txt_desenhar_alpha(c[i], tx + (float)t[i].w + gap,
                                   yb + (float)t[i].h - (float)c[i].h - 1.0f,
                                   a * (i == selI && fEd > 0.5f ? 150 : 89) / 255.0f);
    xx += w[i] + SEG_VAO;
  }
  return tot;
}

void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a) {
  float ar, ag, ab, h = foco ? 10.0f : 6.0f, yy = foco ? y - 2.0f : y;
  int i;
  if (a <= 0.002f) return;
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ x, yy, w, h }, 0.5f, 1, 1, 1, 0.20f * a);
  if (buf > frac + 0.002f) {
    if (buf > 1.0f) buf = 1.0f;
    gfx_cor((GfxRect){ x, yy, w * buf, h }, 0.5f, 1, 1, 1, 0.30f * a);
  }
  // Mesmo o primeiro pixel aparece: o raio 0,5 vale para qualquer largura >= h.
  if (w * frac > 0.5f) {
    float fw = w * frac;
    if (fw < h) gfx_cor((GfxRect){ x, yy, fw, h }, 0.0f, ar, ag, ab, a);
    else gfx_cor((GfxRect){ x, yy, fw, h }, 0.5f, ar, ag, ab, a);
  }
  for (i = 0; i < nCaps; i++)
    gfx_cor((GfxRect){ x + w * caps[i] - 1.5f, yy - 4.0f, 3.0f, h + 8.0f }, 0.5f, 1, 1, 1, 0.55f * a);
  if (foco) {
    float cx = x + w * frac, cy = yy + h * 0.5f;
    gfx_rect((GfxRect){ cx - 26.0f, cy - 20.0f, 52.0f, 56.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             0, 0, 0, 0.5f * a);
    gfx_cor((GfxRect){ cx - 13.0f, cy - 13.0f, 26.0f, 26.0f }, 0.5f, 1, 1, 1, a);
  }
}

void plrui_barra_capitulos(float x, float y, float w, int foco, const float *ticks, int n, float a) {
  float h = foco ? 10.0f : 6.0f, yy = foco ? y - 2.0f : y;
  int i;
  if (a <= 0.002f) return;
  for (i = 0; i < n; i++)
    if (ticks[i] > 0.0f && ticks[i] < 1.0f)
      gfx_cor((GfxRect){ x + w * ticks[i] - 1.0f, yy, 2.0f, h }, 0.0f, 0.06f, 0.06f, 0.07f, 0.85f * a);
}

void plrui_barra_marcas(float x, float y, float w, int foco, const float *marcas, int n, float a) {
  float h = foco ? 10.0f : 6.0f, yy = foco ? y - 2.0f : y;
  int i;
  if (a <= 0.002f || !marcas || n <= 0) return;
  for (i = 0; i < n; i++) {
    if (marcas[i] <= 0.0f || marcas[i] >= 1.0f) continue;
    float mx = x + w * marcas[i];
    gfx_cor((GfxRect){ mx - 1.25f, yy - 3.0f, 2.5f, h + 6.0f }, 0.5f, 0.91f, 0.776f, 0.502f, 0.90f * a);
    gfx_icone((GfxRect){ mx - 6.0f, yy - 16.0f, 12.0f, 12.0f }, "pl_star-f", 0.91f, 0.776f, 0.502f, 0.92f * a);
  }
}

void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a) {
  if (cr < 0.0f) ajustes_acento(&cr, &cg, &cb);
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.55f, a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * a);
  if (frac > 1.0f) frac = 1.0f;
  if (frac > 0.0f && r.w * frac > 0.5f)
    gfx_cor((GfxRect){ r.x, r.y, r.w * frac, r.h }, r.w * frac >= r.h ? 0.5f : 0.0f, cr, cg, cb, a);
}

static void anelPontos(float cx, float cy, float d, int cinza, int sombra, Uint32 agora, float a);
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) {
  anelPontos(cx, cy, d, cinza, 0, agora, a);
}
// O ANEL SOLTO: so os pontos girando, sem disco por tras (dono, 05/10: "tira o
// fundo cinza opaco"). Sem placa, o contraste sobre cena clara vem de uma
// sombra suave sob CADA ponto (um disco preto maior e fraco), nao de um fundo.
void plrui_anel_solto(float cx, float cy, float d, Uint32 agora, float a) {
  anelPontos(cx, cy, d, 0, 1, agora, a);
}
static void anelPontos(float cx, float cy, float d, int cinza, int sombra, Uint32 agora, float a) {
  float cr = 0.953f, cg = 0.949f, cb = 0.937f, rp = d / 14.0f, ra = d * 0.5f - 6.0f;
  int k, giro;
  if (!cinza && !sombra) ajustes_acento(&cr, &cg, &cb);   // solto: branco, o acento some em cena clara
  // Gira por passos de 1/12 (o desenho do mockup e parado; aqui a cauda anda).
  giro = ajustes_animacoes_reduzidas() ? 0 : (int)((agora / 83u) % 12u);
  for (k = 0; k < 12; k++) {
    float ang = (k / 12.0f) * 6.2831853f;
    int idade = ((12 - k) + giro) % 12;
    float op = 0.15f + 0.85f * (float)idade / 11.0f;
    float px = cx + sinf(ang) * ra, py = cy - cosf(ang) * ra;
    if (sombra) {
      float rs = rp + 3.0f;
      gfx_cor((GfxRect){ px - rs, py - rs + 1.0f, rs * 2.0f, rs * 2.0f }, 0.5f, 0, 0, 0, 0.30f * op * a);
    }
    gfx_cor((GfxRect){ px - rp, py - rp, rp * 2.0f, rp * 2.0f }, 0.5f, cr, cg, cb,
            op * a * (cinza ? 0.7f : 1.0f));
  }
}

void plrui_respira(float cx, float cy, float d, Uint32 agora, float a) {
  float cr, cg, cb, p;
  ajustes_acento(&cr, &cg, &cb);
  p = ajustes_animacoes_reduzidas() ? 1.0f
      : 0.70f + 0.30f * sinf((float)agora * (6.2831853f / 1200.0f));
  gfx_rect((GfxRect){ cx - d * 0.5f - 6.0f, cy - d * 0.5f - 6.0f, d + 12.0f, d + 12.0f }, 0,
           GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, 0.22f * a * p);
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, cr, cg, cb, a);
}

void plrui_sep(float x, float yc, float a) {
  gfx_cor((GfxRect){ x, yc - 11.0f, 1.0f, 22.0f }, 0.0f, 1, 1, 1, 0.18f * a);
}

void plrui_tempo(char *b, size_t n, double seg) {
  int t = seg > 0.0 ? (int)(seg + 0.5) : 0, h = t / 3600, m = (t / 60) % 60, s = t % 60;
  if (h > 0) snprintf(b, n, "%d:%02d:%02d", h, m, s);
  else snprintf(b, n, "%d:%02d", m, s);
}

void plrui_limpar_sep(char *s) {
  static const char PONTO[] = "\xc2\xb7";
  char *r, *w, *p;
  int mudou = 1;
  if (!s) return;
  while (mudou) {
    size_t n;
    mudou = 0;
    // pontas: espacos e o ponto medio
    while (*s == ' ' || !strncmp(s, PONTO, 2)) { memmove(s, s + (*s == ' ' ? 1 : 2), strlen(s) - (*s == ' ' ? 1 : 2) + 1); mudou = 1; }
    n = strlen(s);
    while (n && (s[n - 1] == ' ' || (n >= 2 && !strncmp(s + n - 2, PONTO, 2)))) {
      n -= s[n - 1] == ' ' ? 1 : 2; s[n] = 0; mudou = 1;
    }
    // "· ·" (com espacos no meio) vira um so
    for (p = strstr(s, PONTO); p; p = strstr(p + 2, PONTO)) {
      char *q = p + 2;
      while (*q == ' ') q++;
      if (!strncmp(q, PONTO, 2)) { memmove(p, q, strlen(q) + 1); mudou = 1; break; }
    }
  }
  (void)r; (void)w;
}
