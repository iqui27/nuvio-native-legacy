#include "folhatv.h"
#include "ajustes.h"
#include "anim.h"
#include "plrui.h"

void ftv_foco(FtvMola *m, int on, float dt) { anim_mola_exata(&m->x, &m->v, on ? 1.0f : 0.0f, dt, 22.0f, on ? 0.72f : 1.0f); }
static int discreto(void) { return ajustes_player_foco == 2; }
int ftv_tinta(float f) { return f > 0.5f ? (discreto() ? 255 : PLRUI_TINTA_CLARO) : 243; }
void ftv_linha(GfxRect r, float raioPx, float f, float a) {
  if (f <= 0.01f) return;
  if (discreto()) plrui_foco_cinza(r, raioPx, a * anim_clamp(f, 0, 1));
  else plrui_foco_claro(r, raioPx, a * anim_clamp(f, 0, 1));
}
void ftv_cartao(GfxRect r, float raioPx, float f, float g, float a) {
  float F = anim_clamp(f, 0, 1);
  if (F < 0.99f) {
    if (ajustes_vidro()) plrui_superficie(r, raioPx, 1.0f, 0.080f * a * (1 - F), 1.0f, 0.050f * a * (1 - F));
    else gfx_cor(r, raioPx / r.h, 0.160f, 0.166f, 0.192f, a * (1 - F));
  }
  g *= f * (discreto() ? 1.6f : 1.0f);   // 5 px no Claro, 8 no Discreto: sem o branco, o tamanho avisa
  ftv_linha((GfxRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }, raioPx + g, f, a);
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
