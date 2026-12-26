#include "acertafotos.h"
#include "openseek.h"
#include "seekr.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static struct { char chave[96]; double pos, t[ACERTAFOTOS_N]; long off; int n, k, tent; unsigned desde; GfxMini m[ACERTAFOTOS_N]; } F;
void acertafotos_passo(const char *chave, double pos, int parado, unsigned agora) {
  OpenSeekCompartInfo c;
  GLuint tex = 0;
  double cue = -1;
  int i;
  if (chave && F.chave[0] && strcmp(F.chave, chave)) { F.chave[0] = 0; F.n = F.k = 0; }   // outro titulo: as cenas nao valem
  if (!parado || !chave) { F.desde = 0; return; }
  if (!F.desde) { F.desde = agora ? agora : 1; return; }
  if (agora - F.desde < 700u || !openseek_compart_info(&c)) return;
  if (strcmp(F.chave, chave) || fabs(F.pos - pos) > 0.6 || F.off != c.offsetMs) {
    snprintf(F.chave, sizeof F.chave, "%s", chave);
    F.pos = pos; F.off = c.offsetMs; F.n = F.k = F.tent = 0;
  }
  if (F.k >= ACERTAFOTOS_N) return;
  if (!seekr_quadro_lado(fmax(0, pos + 10.0 * (F.k - ACERTAFOTOS_N / 2)), &tex, &cue) || !tex || cue < 0) { if (++F.tent > 120) { F.k++; F.tent = 0; } return; }
  F.k++; F.tent = 0;
  for (i = 0; i < F.n; i++) if (fabs(F.t[i] - cue) < 0.5) return;
  if (!gfx_mini_alvo(&F.m[F.n], 320, 180)) return;
  gfx_mini_comecar(&F.m[F.n], 0, 0, 1);
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_rect((GfxRect){ 0, 0, 320, 180 }, tex, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, 1);
  gfx_tex_aspect_atual = 0;
  gfx_mini_terminar();
  F.t[F.n++] = cue;
}
int acertafotos_ler(double *pos, long *off) { *pos = F.pos; *off = F.off; return F.n; }
double acertafotos_tempo(int i) { return i >= 0 && i < F.n ? F.t[i] : 0; }
void acertafotos_desenhar(int i, GfxRect r, float raio, float a) { if (i >= 0 && i < F.n) gfx_mini_desenhar(&F.m[i], r, raio, a); }
