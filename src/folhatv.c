#include "folhatv.h"
#include "ajustes.h"
#include "anim.h"
#include "plrui.h"

void ftv_foco(FtvMola *m, int on, float dt) { anim_mola_exata(&m->x, &m->v, on ? 1.0f : 0.0f, dt, 22.0f, on ? 0.72f : 1.0f); }
static int discreto(void) { return ajustes_player_foco == 2; }
int ftv_tinta(float f) { return f > 0.5f ? (discreto() ? 255 : PLRUI_TINTA_CLARO) : 243; }
void ftv_linha(GfxRect r, float raioPx, float f, float a) {
  if (f > 0.01f && !discreto()) plrui_foco_claro(r, raioPx, a * anim_clamp(f, 0, 1));
}
void ftv_cartao(GfxRect r, float raioPx, float f, float g, float a) {
  float F = discreto() ? 0.0f : anim_clamp(f, 0, 1);
  if (discreto() && f > 0.01f) {   // a sombra so em volta: por baixo do vidro ela mudaria a cor do cartao
    // Buraco do tamanho do cartao: qualquer resto por dentro vira um fio na borda. O canto arredondado
    // fica sem sombra em 7 px, por isso ela e larga e fraca junto da peca.
    gfx_sombra_vazada((GfxRect){ r.x - 34.0f, r.y - 14.0f, r.w + 68.0f, r.h + 64.0f }, 1.0f, 0, 0.5f, 0, 0, 0,
                      0.70f * a * anim_clamp(f, 0, 1), r);
  }
  if (F < 0.99f) {
    if (ajustes_vidro()) plrui_superficie(r, raioPx, 1.0f, 0.080f * a * (1 - F), 1.0f, 0.050f * a * (1 - F));
    else gfx_cor(r, raioPx / r.h, 0.160f, 0.166f, 0.192f, a * (1 - F));
  }
  if (discreto()) return;
  g *= f;
  ftv_linha((GfxRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }, raioPx + g, f, a);
}
#define FTV_APAGADO 0.52f   // cartao parado ja tem fundo: precisa recuar mais que a linha de lista
static float opacFora = 1.0f;
void ftv_item_ini(GfxRect r, float f) {
  opacFora = gfx_opacidade_grupo;
  if (!discreto()) return;
  gfx_opacidade_grupo *= FTV_APAGADO + (1.0f - FTV_APAGADO) * anim_clamp(f, 0, 1);
  plrui_cresce(r, f);
}
void ftv_item_fim(void) {
  if (!discreto()) return;
  gfx_sem_transformar(); gfx_opacidade_grupo = opacFora;
}
float ftv_texto(TxtEstilo e, const char *s, float x, float yc, float max, int al, float f, float forca, float a) {
  int t = ftv_tinta(f);
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_corta(e, s, t, t, t, 255, max);
  if (al) x -= (float)l.w * (al == 2 ? 0.5f : 1.0f);
  // Texto secundario ganha forca sobre a luz do foco.
  txt_desenhar_alpha(l, x, yc - (float)l.h * 0.5f, a * (f > 0.5f && forca < 0.82f ? fmaxf(forca, discreto() ? 0.82f : 0.74f) : forca));
  return (float)l.w;
}
void ftv_icone(const char *ic, float x, float yc, float tam, float f, float forca, float a) {
  float t = ftv_tinta(f) / 255.0f;
  gfx_icone((GfxRect){ x, yc - tam * 0.5f, tam, tam }, ic, t, t, t, a * (f > 0.5f && forca < 0.82f ? fmaxf(forca, discreto() ? 0.82f : 0.74f) : forca));
}
