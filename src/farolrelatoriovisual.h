#ifndef NV_FAROLRELATORIOVISUAL_H
#define NV_FAROLRELATORIOVISUAL_H

#include "ajustes.h"
#include "farolfoco.h"
#include "textopeso.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "modal21_topo.h"
#include "nv_tokens.h"
#include "text.h"

/* As Folhas e Perguntas do F09 têm os preenchimentos opacos do mestre Pencil. */
#define FR_SOLIDO_FOLHA NV_C_V3_BG
#define FR_SOLIDO_PERGUNTA NV_C_SOLID_INFO
#define FR_TEXTO  NV_C_GLASS_FG
#define FR_SUAVE  NV_C_GLASS_FG_66
#define FR_LINHA  28.0f

/* Os testes legados isolam os módulos do relógio e dos perfis. */
extern float modal21_cabecalho(GfxRect, float, float, const char *, const char *,
                               const char *, unsigned, float) __attribute__((weak));
extern const ContaPerfil *perfis_item_ativo(void) __attribute__((weak));
extern int ajustes_relogio_12h(void) __attribute__((weak));
extern int layout_modo_mobile(void) __attribute__((weak));
extern __attribute__((weak)) void gfx_luz_canto(GfxRect, float, float, float, float,
                                               float, float, float, float);
extern __attribute__((weak)) void gfx_material_tv(GfxRect, float, int, float);
extern __attribute__((weak)) GLuint gfx_modal_blur_obter(void);
extern __attribute__((weak)) GLuint gfx_vidro_fonte_fixa(GLuint);
extern __attribute__((weak)) void gfx_vidro_cobrir(void);
extern __attribute__((weak)) int gfx_efeitos_leves(void);
extern __attribute__((weak)) int gfx_efeitos_minimos(void);

static inline void fr_cor(GfxRect r, float raio, unsigned cor, float alfa) {
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alfa);
}

static inline void fr_veu(float alfa) {
  unsigned cor = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  // A tela inteira na camada de quem chama (o Resolver liga a escala).
  fr_cor((GfxRect){ 0, 0, NV_TELA_W / gfx_escala(), NV_TELA_H / gfx_escala() }, 0, cor, alfa);
}

static inline void fr_painel(GfxRect r, int folha, float alfa) {
  float raio = (float)NV_R_ISLAND / r.h;
  int vidro = ajustes_vidro();
  if (vidro && gfx_material_tv && layout_modo_mobile && layout_tv_ativo()) {
    int usarBlur = gfx_modal_blur_obter && gfx_vidro_fonte_fixa &&
                   (!gfx_efeitos_leves || !gfx_efeitos_leves()) &&
                   (!gfx_efeitos_minimos || !gfx_efeitos_minimos());
    if (usarBlur) {
      GLuint blur = gfx_modal_blur_obter();
      if (gfx_vidro_cobrir) gfx_vidro_cobrir();
      GLuint ant = gfx_vidro_fonte_fixa(blur);
      gfx_material_tv(r, raio, folha ? GFX_MAT_ILHA : GFX_MAT_MODAL, alfa);
      gfx_vidro_fonte_fixa(ant);
    } else {
      gfx_material_tv(r, raio, folha ? GFX_MAT_ILHA : GFX_MAT_MODAL, alfa);
    }
  } else if (vidro) gfx_vidro_painel(r, raio, folha ? .78f : .85f, alfa);
  else fr_cor(r, NV_R_ISLAND, folha ? FR_SOLIDO_FOLHA : FR_SOLIDO_PERGUNTA, alfa);
  if (gfx_luz_canto)
    gfx_luz_canto(r, raio, 0, 0, folha ? 416 : 520, 1, 1, 1, (vidro ? .07f : .04f) * alfa);
}

static inline void fr_texto(TxtEstilo estilo, const char *s, float x, float y,
                            float w, unsigned cor, float alfa) {
  if (alfa <= .002f) return;
  TxtLinha l = txt_linha_corta(estilo, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, y, GFX_TOK_A(cor) * alfa);
}

static inline float fr_bloco(const char *s, GfxRect r, unsigned cor, float alfa, int max) {
  return txt_bloco(TXT_PAPEL_BODY, s, GFX_TOK_BYTES(cor), r.x, r.y, r.w,
                   FR_LINHA, GFX_TOK_A(cor) * alfa, max);
}

static inline void fr_topo(GfxRect caixa, float recuo, float y, const char *s, float alfa) {
  if (modal21_cabecalho && perfis_item_ativo && ajustes_relogio_12h)
    modal21_cabecalho_relogio(caixa, recuo, y, s, alfa);
  else
    fr_texto(TXT_PAPEL_TITLE, s, caixa.x + recuo, y, caixa.w - 2 * recuo, FR_TEXTO, alfa);
}

static inline void fr_botao_pintar(GfxRect r, const char *s, int foco, unsigned repouso, float alfa) {
  float tr = GFX_TOK_R(repouso), tg = GFX_TOK_G(repouso), tb = GFX_TOK_B(repouso);
  if (alfa <= .002f) return;
  if (foco) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(r, .5f, ar, ag, ab, alfa);
    tr = tg = tb = ajustes_acento_tinta(NULL, NULL, NULL);
  }
  TxtLinha l = txt_linha_corta(foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L, s,
                              (int)(tr * 255), (int)(tg * 255), (int)(tb * 255), 255, r.w - 24);
  txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, alfa);
}

static inline void fr_botao(GfxRect r, const char *s, int foco, unsigned repouso, float alfa) {
  float f = farol_foco(s, foco);
  if (alfa <= .002f || f <= 0.f || f >= 1.f) { fr_botao_pintar(r, s, f > 0.f, repouso, alfa); return; }
  float ar, ag, ab;
  int t = (int)(ajustes_acento_tinta(&ar, &ag, &ab) * 255);
  gfx_cor(r, .5f, ar, ag, ab, alfa * f);
  TxtLinha l0 = txt_linha_corta(TXT_PAPEL_BODY_L, s, GFX_TOK_BYTES(repouso), 255, r.w - 24);
  TxtLinha l1 = txt_linha_corta(TXT_PAPEL_T22B, s, t, t, t, 255, r.w - 24);
  texto_peso(l0, l1, r.x + (r.w - texto_peso_larg(l0, l1, f)) * .5f, r.y + r.h * .5f, f, 1, 1, 1, alfa);
}

#endif
