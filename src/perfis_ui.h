#ifndef NV_PERFIS_UI_H
#define NV_PERFIS_UI_H

#include "ajustes.h"
#include "fluxo00_ui.h"
#include "focovivo.h"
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

// Foco de 0 a 1 (focovivo.h): a cor do meio entre o repouso e o foco, e a mesma
// linha BRANCA tingida por ela. Interpolar em txt_linha criaria textura por quadro.
static inline unsigned perfis_ui_meio(unsigned repouso, unsigned foco, float f) {
  unsigned r = 0;
  if (f <= 0.0f) return repouso;
  if (f >= 1.0f) return foco;
  for (int k = 0; k < 32; k += 8) {
    float a = (float)((repouso >> k) & 255u), b = (float)((foco >> k) & 255u);
    r |= (unsigned)(a + (b - a) * f + 0.5f) << k;
  }
  return r;
}
static inline void perfis_ui_tom(TxtLinha branca, float x, float y, unsigned cor, float a) {
  txt_desenhar_tom(branca, x, y, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Dois pesos do mesmo texto: um cede ao outro no lugar, sem empurrar ninguem.
static inline void perfis_ui_peso(TxtLinha repouso, float xr, TxtLinha foco, float xf, float y,
                                  unsigned cor, float f, float a) {
  if (f < 0.996f) perfis_ui_tom(repouso, xr, y, cor, a * (1.0f - f));
  if (f > 0.004f) perfis_ui_tom(foco, xf, y, cor, a * f);
}

static inline void perfis_ui_texto(TxtLinha texto, GfxRect r, float a) {
  txt_desenhar_alpha(texto, r.x + (r.w - texto.w) * 0.5f, r.y + (r.h - texto.h) * 0.5f, a);
}

// Foto de perfil. O PNG recortado (memoji, avatar do Studio) traz a propria
// silhueta e vai inteiro; a foto opaca entra no mesmo circulo da letra.
static inline void perfis_ui_foto(GfxRect r, GLuint tex, float aspecto, int opaca, float a) {
  gfx_tex_aspect_atual = opaca ? aspecto : 0.0f;
  if (opaca) {
    gfx_card_forcar_cover_atual = 1;
    gfx_rect(r, tex, GFX_CARD, 0, 0, 0, 0.5f, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0;
  } else gfx_rect(r, tex, GFX_ARTE, 0, 0, 0, 0, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
  gfx_tex_aspect_atual = 0.0f;
}

// PIN e Gerenciar compartilham o mesmo escurecimento. O cache do vidro
// captura o seletor antes do modal e reaproveita a textura entre quadros.
// No solido ou sob pressao, preserva o contraste sem fazer a captura. Com o
// mural de filmes o cache ja e dele: o chamador pede o veu sem desfoque.
static inline void perfis_ui_veu_fluxo00(float a, int desfoque) {
  if (a <= 0.002f) return;
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  GLuint fundo = desfoque ? gfx_modal_blur_obter() : 0;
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

// Selo do PIN: 62x25 nas listas e na fila de 8, 76x31 na fila com 3 perfis.
typedef struct { float icone, padX, padY, vao; TxtEstilo estilo; unsigned tinta; } PerfisSelo;
static inline PerfisSelo perfis_ui_selo_medidas(int grande) {
  if (grande) return (PerfisSelo){16, 13, 6, 6, txt_papel_vod(16, 700), NV_C_P8_PIN_FG};
  return (PerfisSelo){14, NV_SP_FLOW00_CAPTION, NV_SP_ICON_LABEL, NV_SP_ICON_LABEL, F00_TXT(MIN), NV_C_GLASS_FG_66};
}
static inline float perfis_ui_largura_pin(int grande) {
  PerfisSelo m = perfis_ui_selo_medidas(grande);
  return m.icone + m.vao + txt_largura(m.estilo, "PIN") + 2 * m.padX;
}

static inline void perfis_ui_selo_pin(float x, float y, int emLinha, int grande, float a) {
  PerfisSelo m = perfis_ui_selo_medidas(grande);
  TxtLinha texto = txt_linha_bruta(m.estilo, "PIN", GFX_TOK_BYTES(m.tinta), 255);
  float w = m.icone + m.vao + texto.w + 2 * m.padX;
  float h = texto.h + 2 * m.padY;
  GfxRect r = { emLinha ? x : x - w * 0.5f, emLinha ? y - h * 0.5f : y, w, h };
  perfis_ui_cor(r, h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  perfis_ui_icone((GfxRect){ r.x + m.padX, r.y + (h - m.icone) * 0.5f, m.icone, m.icone }, "aj_lock", m.tinta, a);
  txt_desenhar_alpha(texto, r.x + m.padX + m.icone + m.vao, r.y + m.padY, a * GFX_TOK_A(m.tinta));
}

// Acao em pilula do Fluxo 00: icone de 22 e rotulo LABEL, centrados. O foco e o
// papel elevado, sem aro; em repouso quem chama ja pintou o chip do material.
static inline void perfis_ui_acao(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  unsigned tinta = perfis_ui_meio(NV_C_GLASS_FG_88, NV_C_P8_MANAGE_INK, f);
  if (f > 0.004f) { fluxo00_luz(r, a * f); fluxo00_papel(r, r.h * 0.5f, a * f); }
  TxtLinha t = txt_linha_bruta(F00_TXT(LABEL), rotulo, 255, 255, 255, 255);
  float x = r.x + (r.w - 22 - NV_SP_BUTTONS - t.w) * 0.5f;
  perfis_ui_icone((GfxRect){x, r.y + (r.h - 22) * 0.5f, 22, 22}, icone, tinta, a);
  perfis_ui_tom(t, x + 22 + NV_SP_BUTTONS, r.y + (r.h - t.h) * 0.5f, tinta, a);
}

// O loader-circle das pranchas: `lado` é a caixa de 24 do ícone, com o traço de 2.
static inline void perfis_ui_spinner(float cx, float cy, float lado, Uint32 agora, int reduzida, float a) {
  float d = lado * 20.0f / 24.0f;
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  gfx_arco(r, lado / 12.0f, reduzida ? 0.25f : (agora % 1100) / 1100.0f, 0.80f,
           GFX_TOK_RGBA(NV_C_GLASS_FG_88) * a);
}

static inline float perfis_ui_hint(float x, float y, const char *tecla, const char *acao,
                                  int centralizado, float a) {
  TxtLinha k = txt_linha_bruta(F00_TXT(MIN), i18n(tecla), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
  TxtLinha t = txt_linha_bruta(F00_TXT(CAPTION), i18n(acao), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float kw = k.w + 2 * NV_SP_IN_BADGE;
  float w = kw + NV_SP_IN_BADGE + t.w;
  if (centralizado) x -= w * 0.5f;
  GfxRect r = { x, y, kw, NV_TXT_BODY_SIZE };
  perfis_ui_cor(r, NV_R_BADGE, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  perfis_ui_texto(k, r, a);
  txt_desenhar_alpha(t, x + kw + NV_SP_IN_BADGE, y + (r.h - t.h) * 0.5f, a * GFX_TOK_A(centralizado ? NV_C_GLASS_FG_55 : NV_C_GLASS_FG_66));
  return x + w;
}

#endif
