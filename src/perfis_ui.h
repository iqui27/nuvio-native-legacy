#ifndef NV_PERFIS_UI_H
#define NV_PERFIS_UI_H

#include "ajustes.h"
#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "text.h"
#include "idioma.h"

#define PERFIS_TXT(papel) txt_papel(NV_TXT_##papel##_SIZE, NV_TXT_##papel##_WEIGHT)

// «Voltar» em pílula, para quem não tem tecla de voltar (iOS no seletor,
// Android Mobile): só no layout mobile COM toque. ponteiro_tem_toque() sozinho
// não basta: Android TV e Android Mobile compartilham -DNV_ANDROID
// -DNV_TOUCH_UI, onde ele vale 1 sempre, e a TV não pode ganhar um controle
// que o D-pad não alcança. layout_modo_mobile() é 1 em iOS/Android Mobile/
// Dobrável e 0 na TV, no Preview TV e no Desktop largo.
static inline int perfis_ui_voltar_toque_ativo(void) {
  return layout_modo_mobile() && ponteiro_tem_toque();
}

static inline void perfis_ui_cor(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline void perfis_ui_texto(TxtLinha texto, GfxRect r, float a) {
  txt_desenhar_alpha(texto, r.x + (r.w - texto.w) * 0.5f, r.y + (r.h - texto.h) * 0.5f, a);
}

// PIN e Gerenciar compartilham o mesmo escurecimento. O cache do vidro
// captura o seletor antes do modal e reaproveita a textura entre quadros.
// No solido ou sob pressao, preserva o contraste sem fazer a captura.
static inline void perfis_ui_veu_fluxo00(float a) {
  if (a <= 0.002f) return;
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  GLuint fundo = gfx_modal_blur_obter();
  if (fundo) {
    // GFX_SNAP compoe o dim da prancha e a imagem em uma unica passada.
    gfx_rect(tela, fundo, GFX_SNAP, 0.60f, 1, 1, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  } else {
    perfis_ui_cor(tela, 0, NV_C_BG_NEUTRAL, 0.60f * a);
  }
}

static inline void perfis_ui_modal_fluxo00(GfxRect r, float a) {
  perfis_ui_cor(r, NV_R_ISLAND, ajustes_vidro() ? NV_C_FLOW00_PIN_MODAL : NV_C_GLASS_SOLID, a);
  gfx_anel(r, NV_R_ISLAND / r.h, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGBA(NV_C_GLASS_DIVIDER) * a);
}

static inline void perfis_ui_painel(GfxRect r, float a) {
  int vidro = ajustes_vidro() && !gfx_efeitos_minimos();
  if (vidro) {
    int aro = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_material(r, (float)NV_R_ISLAND / r.h, GFX_VIDRO_DENS_MODAL, a);
    gfx_vidro_sem_aro = aro;
  }
  if (!vidro && !ajustes_vidro() && a >= 0.9995f && gfx_opt_a4_ativo())
    gfx_cor_painel(r, (float)NV_R_ISLAND / r.h, GFX_TOK_RGB(NV_C_GLASS_SOLID),
                   GFX_TOK_A(NV_C_GLASS_SOLID) * a);
  else perfis_ui_cor(r, NV_R_ISLAND, vidro ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, a);
  gfx_anel(r, (float)NV_R_ISLAND / r.h, NV_BORDER_FLOW00_HAIRLINE,
           GFX_TOK_RGBA(NV_C_GLASS_DIVIDER) * a);
}

static inline void perfis_ui_brilho(GfxRect r, float raio, float blur, float dy, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  GfxRect sombra = { r.x - blur, r.y + dy - blur, r.w + 2 * blur, r.h + 2 * blur };
  gfx_rect(sombra, 0, GFX_SOMBRA, 1, 2 * blur, 0, (raio + blur) / sombra.h,
           ar, ag, ab, GFX_TOK_A(NV_C_ACCENT_GLOW) * a);
}

static inline void perfis_ui_icone(GfxRect r, const char *nome, unsigned cor, float a) {
  gfx_icone(r, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static inline float perfis_ui_largura_pin(void) {
  return 14.0f + NV_SP_ICON_LABEL + txt_largura(PERFIS_TXT(MIN), "PIN") + 2 * NV_SP_FLOW00_CAPTION;
}

static inline void perfis_ui_selo_pin(float x, float y, int emLinha, float a) {
  const unsigned tinta = NV_C_GLASS_FG_66;
  const float icone = 14.0f, pad = NV_SP_FLOW00_CAPTION;
  TxtLinha texto = txt_linha_bruta(PERFIS_TXT(MIN), "PIN", GFX_TOK_BYTES(tinta), 255);
  float w = icone + NV_SP_ICON_LABEL + texto.w + 2 * pad;
  float h = texto.h + 2 * NV_SP_ICON_LABEL;
  GfxRect r = { emLinha ? x : x - w * 0.5f, emLinha ? y - h * 0.5f : y, w, h };
  perfis_ui_cor(r, h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  perfis_ui_icone((GfxRect){ r.x + pad, r.y + (h - icone) * 0.5f, icone, icone }, "aj_lock", tinta, a);
  txt_desenhar_alpha(texto, r.x + pad + icone + NV_SP_ICON_LABEL, r.y + NV_SP_ICON_LABEL,
                     a * GFX_TOK_A(tinta));
}

static inline void perfis_ui_spinner(float cx, float y, Uint32 agora, int reduzida, float a) {
  const float lado = NV_SP_FLOW00_PANEL;
  GfxRect r = { cx - lado * 0.5f, y, lado, lado };
  gfx_arco(r, NV_FOCUS_RING_W, reduzida ? 0.0f : (agora % 1100) / 1100.0f, 0.69f,
           GFX_TOK_RGBA(NV_C_GLASS_FG_88) * a);
}

static inline float perfis_ui_hint(float x, float y, const char *tecla, const char *acao,
                                  int centralizado, float a) {
  TxtLinha k = txt_linha_bruta(PERFIS_TXT(MIN), i18n(tecla), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
  TxtLinha t = txt_linha_bruta(PERFIS_TXT(CAPTION), i18n(acao), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
  float kw = k.w + 2 * NV_SP_IN_BADGE;
  float w = kw + NV_SP_IN_BADGE + t.w;
  if (centralizado) x -= w * 0.5f;
  GfxRect r = { x, y, kw, NV_TXT_BODY_SIZE };
  perfis_ui_cor(r, NV_R_BADGE, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  perfis_ui_texto(k, r, a);
  txt_desenhar_alpha(t, x + kw + NV_SP_IN_BADGE, y + (r.h - t.h) * 0.5f, a);
  return x + w;
}

#endif
