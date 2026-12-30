// Sonda do teste canto_raio: anota o raio (fracao da altura) que cada tela
// entrega ao shader, sem deixar de desenhar.
#include "gfx.h"
void sonda(GfxRect r, float raio);
static inline void s_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) {
  sonda(r, ra); gfx_cor(r, ra, cr, cg, cb, ca);
}
static inline void s_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) {
  sonda(r, ra); gfx_anel(r, ra, esp, cr, cg, cb, ca);
}
static inline void s_luz(GfxRect r, float ra, float cx, float cy, float al, float cr, float cg, float cb, float ca) {
  sonda(r, ra); gfx_luz_canto(r, ra, cx, cy, al, cr, cg, cb, ca);
}
static inline void s_vidro(GfxRect r, float ra, float dens, float a, float sr, float sg, float sb, float sa) {
  sonda(r, ra); gfx_vidro_ou_solido(r, ra, dens, a, sr, sg, sb, sa);
}
#define gfx_cor             s_cor
#define gfx_anel            s_anel
#define gfx_luz_canto       s_luz
#define gfx_vidro_ou_solido s_vidro
