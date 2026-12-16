#ifndef NV_SENSEOVERLAY_RENDER_H
#define NV_SENSEOVERLAY_RENDER_H

#include "sensepalco.h"

#ifdef RESOLVER_TESTE
#pragma weak gfx_opacidade_grupo
#endif

static void overlayPilha(GfxRect r, const char *rotulo, const char *icone, int fundo,
                         int foco, float a) {
  unsigned tinta = foco ? NV_C_GLASS_TINTA : NV_C_GLASS_FG_88;
  TxtEstilo fonte = foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L;
  const float larguraIcone = icone ? 30.0f : 0.0f;
  TxtLinha l = txt_linha_corta_bruta(fonte, rotulo, GFX_TOK_BYTES(tinta), 255,
                                     r.w - 28.0f - larguraIcone);
  if (foco) {
    sense_sombra(r, r.h * 0.5f, 10, 28, 0.30f * a);
    sense_cor(r, 0.5f, NV_C_OSK_FOCUS_PAPER, a);
  } else if (fundo) {
    sense_cor(r, 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  }
  float x = r.x + (r.w - l.w - larguraIcone) * 0.5f;
  if (icone) gfx_icone((GfxRect){ x, r.y + 18, 20, 20 }, icone, GFX_TOK_RGB(tinta), a);
  txt_desenhar_alpha(l, x + larguraIcone, r.y + (r.h - l.h) * 0.5f, GFX_TOK_A(tinta) * a);
}

static void overlayPalco(GfxRect stage, const char *frase, const char *hora,
                         const char *inicial, int erro, int desfeito, float a) {
  if (!erro && !desfeito) {
    sense_palco_estado(stage, frase, hora, inicial, SENSE_CAUSA, a);
    if (ajustes_vidro()) {
      float r = NV_R_ISLAND / stage.h;
      gfx_luz_canto(stage, r, 170, stage.h - 30, 590, GFX_TOK_RGB(NV_C_GLASS_FG), 0.10f * a);
      gfx_luz_canto(stage, r, 1280, stage.h + 40, 650, GFX_TOK_RGB(NV_C_GLASS_FG), 0.13f * a);
    }
    return;
  }
  int vidro = ajustes_vidro();
  float r = NV_R_ISLAND / stage.h;
  sense_sombra(stage, NV_R_ISLAND, 24, 64, 0.60f * a);
  if (vidro && SENSE_TEM(gfx_material_tv)) gfx_material_tv(stage, r, GFX_MAT_MODAL, a);
  else if (vidro) gfx_vidro_painel(stage, r, GFX_TOK_A(NV_C_GLASS_MODAL), a);
  else sense_cor(stage, r, NV_C_SOLID_INFO, a);
  unsigned borda = vidro ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE;
  unsigned quente = erro ? NV_C_STATUS_RED : NV_C_AMBER;
  float tinta = (vidro ? 1.0f : 0.78f) * a;
  gfx_luz_canto(stage, r, 30, -25, 650, GFX_TOK_RGB(quente), (erro ? 0.54f : 0.39f) * tinta);
  gfx_luz_canto(stage, r, 400, -60, 680, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.48f * tinta);
  gfx_luz_canto(stage, r, 740, -42, 680, GFX_TOK_RGB(erro ? NV_C_SENSE_VIOLET : NV_C_SENSE_BLUE), 0.49f * tinta);
  gfx_luz_canto(stage, r, 1110, -60, 580, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.28f * tinta);
  gfx_luz_canto(stage, r, 1435, -15, 650, GFX_TOK_RGB(quente), (erro ? 0.50f : 0.38f) * tinta);
  gfx_anel(stage, r, 1, GFX_TOK_RGB(borda), GFX_TOK_A(borda) * a);

  float x = stage.x + NV_SP_FLOW00_PANEL, cy = stage.y + 56;
  GfxRect campo = { x, cy - 28, stage.w - 283, 56 };
  sense_cor(campo, 0.5f, vidro ? NV_C_GLASS_BG : NV_C_V3_BG, (vidro ? 0.55f : 1.0f) * a);
  gfx_anel(campo, 0.5f, 1, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  GfxRect orbe = { x + 15, cy - 16, 32, 32 };
  gfx_luz_canto(campo, 0.5f, 31, 28, 48, GFX_TOK_RGB(quente), (erro ? 0.10f : 0.55f) * a);
  gfx_anel(orbe, 0.5f, erro ? 1.5f : 2, GFX_TOK_RGB(quente), a);
  GfxRect glifo = { x + 21, cy - 10, 20, 20 };
  if (desfeito && SENSE_TEM(gfx_degrade)) {
    const float pos[] = {0, 0.48f, 1};
    const unsigned cor[] = {NV_C_SENSE_MAGENTA, NV_C_SENSE_VIOLET, NV_C_SENSE_CYAN};
    float anterior = gfx_opacidade_grupo;
    gfx_opacidade_grupo *= a;
    gfx_degrade(glifo, 10, 0, 3, pos, cor);
    gfx_opacidade_grupo = anterior;
  } else sense_cor(glifo, 0.5f, NV_C_GLASS_FG_45, a);
  GfxRect status = { x + 32, cy + 1, 20, 20 };
  sense_cor(status, 0.5f, NV_C_V3_BG, a);
  sense_cor((GfxRect){ status.x + 2, status.y + 2, 16, 16 }, 0.5f, quente, a);
  gfx_icone((GfxRect){ status.x + 4, status.y + 4, 12, 12 },
            erro ? "aj_minus" : "aj_corner-up-left", GFX_TOK_RGB(NV_C_GLASS_FG), a);
  sense_texto(TXT_PAPEL_BODY_L, frase, x + 62, cy, campo.w - 128, NV_C_GLASS_FG, a);
  unsigned chip = vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  float fim = x + campo.w;
  sense_cor((GfxRect){ fim - 48, cy - 18, 36, 36 }, 0.5f, chip, a);
  gfx_icone((GfxRect){ fim - 39, cy - 9, 18, 18 }, "aj_arrow-up", GFX_TOK_RGB(NV_C_GLASS_FG), 0.66f * a);
  sense_cor((GfxRect){ fim + 14, cy - 24, 48, 48 }, 0.5f, chip, a);
  gfx_icone((GfxRect){ fim + 27, cy - 11, 22, 22 }, "aj_sliders-horizontal", GFX_TOK_RGB(NV_C_GLASS_FG), 0.88f * a);
  sense_relogio(fim + 76, cy, hora, inicial, a);
}
#endif
