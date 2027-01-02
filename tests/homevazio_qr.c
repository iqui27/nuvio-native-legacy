// O QR da Home vazia com a margem que a camera do celular pede: quatro modulos
// brancos em volta do simbolo, dentro da placa. So a conta do desenho: gfx, texto
// e GL sao dubles.
#include "gfx.h"
#undef glGenTextures
#undef glBindTexture
#undef glPixelStorei
#undef glTexImage2D
#undef glTexParameteri
#define glGenTextures(n, t)         (*(t) = 7)
#define glBindTexture(a, t)         ((void)0)
#define glPixelStorei(a, b)         ((void)0)
#define glTexImage2D(a, b, c, w, h, d, e, f, px) texGravar(w, h, px)
#define glTexParameteri(a, b, c)    ((void)0)
#include <assert.h>
#include <stdio.h>
static int texW, texBorda;
static void texGravar(int w, int h, const unsigned char *px) {
  assert(w == h);
  texW = w; texBorda = w;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      if (!px[(y * w + x) * 3]) {   // modulo preto: a borda branca vai ate o mais proximo do canto
        int b = x < y ? x : y, c = w - 1 - (x > y ? x : y);
        if (b < texBorda) texBorda = b;
        if (c < texBorda) texBorda = c;
      }
}
#include "../src/homevazio.c"

float gfx_tex_aspect_atual;
float gfx_escala(void) { return 1.0f; }
static GfxRect branca, qr;
static int nQr;
int addons_n(void) { return 0; }
int addons_tem_catalogo(int i) { (void)i; return 0; }
int sessao_logada(void) { return 0; }
int desc_montando(void) { return 0; }
SyncEstado sync_estado(void) { return SYNC_PRONTO; }
unsigned sync_ultimo_ok(void) { return 0; }
int sync_manual_addons(void) { return 1; }
unsigned ajustes_tinta_sobre_acento(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 0.5f; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn g, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)g; (void)a; (void)b;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l = {0}; (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; l.w = 200; l.h = 30; return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { (void)w; return txt_linha(e, s, r, g, b, a); }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; return lh * (float)n;
}
void gfx_vidro_ou_solido(GfxRect r, float q, float d, float a, float sr, float sg, float sb, float sa) {
  (void)r; (void)q; (void)d; (void)a; (void)sr; (void)sg; (void)sb; (void)sa;
}
void gfx_anel(GfxRect r, float q, float e, float cr, float cg, float cb, float ca) {
  (void)r; (void)q; (void)e; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect c, float q, float dx, float dy, float bl, unsigned cor) {
  (void)c; (void)q; (void)dx; (void)dy; (void)bl; (void)cor;
}
void gfx_cor(GfxRect r, float q, float cr, float cg, float cb, float ca) {
  (void)q; (void)ca; if (cr == 1 && cg == 1 && cb == 1) branca = r;
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float q, float cr, float cg, float cb, float ca) {
  (void)m; (void)f; (void)px; (void)py; (void)q; (void)cr; (void)cg; (void)cb; (void)ca;
  if (t == 7) { qr = r; nQr++; }
}
void gfx_tex_esquecer(GLuint t) { (void)t; }
// Um desenho que recorte a textura tambem liga aqui: a margem e que o reprova.
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRecorteAnt r = {0}; (void)x; (void)y; (void)w; (void)h; return r;
}
void gfx_recorte_voltar(GfxRecorteAnt r) { (void)r; }

int main(void) {
  float modulo, simbolo, margem;
  homevazio_desenhar(1);
  assert(nQr == 1 && texW > 8 && texBorda == 4);
  modulo = qr.w / (float)texW;
  simbolo = qr.x + 4 * modulo;           // onde comeca o primeiro modulo
  margem = (simbolo - branca.x) / modulo;   // so a placa branca: fora dela e o vidro do cartao
  printf("homevazio_qr: modulo %.2f px, margem %.2f modulos\n", modulo, margem);
  assert(margem >= 4.0f && modulo >= 6.0f);
  assert(qr.w == qr.h && qr.x >= branca.x && qr.y >= branca.y &&
         qr.x + qr.w <= branca.x + branca.w && qr.y + qr.h <= branca.y + branca.h);
  puts("homevazio_qr: PASS");
  return 0;
}
