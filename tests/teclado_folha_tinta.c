// O FOCO DO TECLADO DA FOLHA: a letra em foco e escura sobre a placa clara, e a tecla que
// perde o foco apaga antes de a nova acender (sem fila de teclas acesas ao correr).
#include "folhatv.h"

static float visto[3];
static int nTexto;
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)s; (void)a;
  visto[0] = (float)r / 255.0f; visto[1] = (float)g / 255.0f; visto[2] = (float)b / 255.0f;
  return (TxtLinha){ .w = 20, .h = 30 };
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float m) {
  (void)m; return txt_linha_bruta(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; nTexto++; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  (void)l; (void)x; (void)y; (void)a;
  visto[0] = r; visto[1] = g; visto[2] = b; nTexto++;
}

// Sem tela: o resto do desenho nao faz nada.
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 0.5f; }
void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n, const float *pos, const unsigned *cor) {}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {}
void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor, float alfaCartao) {}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {}
void gfx_recorte_voltar(GfxRecorteAnt ant) {}
void celb_qr_desenhar_placa(const char *url, float x, float y, float lado, float raio, float a) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) {}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn focar, PonteiroFn ativar, int a, int b) {}
int ajustes_vidro(void) { return 0; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary, float raio, float cr, float cg, float cb, float ca) {}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance, float cr, float cg, float cb, float ca) {}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {}
void gfx_sem_transformar(void) {}
int ajustes_foco_acento(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
int gfx_piso_copiar(void) { return 0; }
unsigned gfx_piso_geracao(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) { return 0; }
int ponteiro_ativo(void) { return 0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { return (GfxRecorteAnt){0}; }

static int falhas;
static void tinta(const char *caso, unsigned quer) {
  float d = fabsf(visto[0] - GFX_TOK_R(quer)) + fabsf(visto[1] - GFX_TOK_G(quer)) + fabsf(visto[2] - GFX_TOK_B(quer));
  if (nTexto == 1 && d < 0.02f) return;
  falhas++;
  printf("FALHOU: %s: %d texto(s), tinta %.2f %.2f %.2f, esperado %08X\n", caso, nTexto, visto[0], visto[1], visto[2], quer);
}
static void desenha(const Folha *f) { nTexto = 0; tfCenaDesenhar(f, &f->cena[f->at], 0, 0, 1, 0, 1, 900); }

int main(void) {
  static Folha f;
  GfxRect tecla = { 100, 200, 82, 82 };
  TfCena *c;
  // A cena do teclado: o foco sobe com a mola das paginas (c->sobe).
  c = tfMontar(&f, 1, 0, TF_TECLADO, "Titulo", 0); c->sobe = 1;
  tfFoco(c, TFF_TECLA, tecla, 14);
  tfTexto(c, 0, "a", 141, 241, 0, NV_C_GLASS_FG, TF_CEN);
  tfMoverFoco(&f, 0.016f, 0);
  desenha(&f); tinta("tecla em foco", NV_C_OSK_FOCUS_INK);
  // Correr: a cada 33 ms o foco vai para a tecla seguinte. Nunca duas acesas de verdade.
  for (int n = 1; n < 40; n++) {
    float soma = 0;
    int acesas = 0;
    c = tfMontar(&f, 1, 0, TF_TECLADO, "Titulo", 0); c->sobe = 1;
    tfFoco(c, TFF_TECLA, (GfxRect){ 100 + 94 * (float)(n % 10), 200 + 94 * (float)(n / 10), 82, 82 }, 14);
    for (int q = 0; q < 2; q++) {
      tfMoverFoco(&f, 0.0165f, 0);
      soma = 0; acesas = 0;
      for (int i = 0; i < TF_LUZES; i++) { float v = f.luz[i].v > 0 ? tfLuzA(&f, i) : 0; soma += v; acesas += v > 0.5f; }
      if (acesas > 1 || soma > 1.05f) { falhas++; printf("FALHOU: rastro na tecla %d: %d acesas, soma %.2f\n", n, acesas, soma); }
    }
  }
  // Parado, so a ultima fica acesa, e a do lado continua clara.
  for (int q = 0; q < 30; q++) tfMoverFoco(&f, 0.0165f, 0);
  { int vivas = 0; for (int i = 0; i < TF_LUZES; i++) vivas += f.luz[i].v > 0; if (vivas != 1) { falhas++; printf("FALHOU: %d luzes no repouso\n", vivas); } }
  tfTexto(c, 0, "b", 141, 241, 0, NV_C_GLASS_FG, TF_CEN);
  desenha(&f); tinta("tecla em repouso", NV_C_GLASS_FG);
  // Nas outras folhas a tinta segue a luz da folha, acesa e apagada.
  c = tfMontar(&f, 2, 0, TF_LISTA, "Titulo", 0); c->sobe = 0; memset(f.luz, 0, sizeof f.luz);
  tfTexto(c, 0, "c", 141, 241, 0, NV_C_GLASS_FG, TF_CEN);
  f.luz[0].r = tecla; f.luz[0].tipo = TFF_BRANCO; f.luz[0].v = 1;
  desenha(&f); tinta("item aceso pela folha", NV_C_OSK_FOCUS_INK);
  c = tfMontar(&f, 2, 0, TF_LISTA, "Titulo", 0); c->sobe = 0;
  tfTexto(c, 0, "c", 141, 241, 0, NV_C_OSK_FOCUS_INK, TF_CEN);
  f.luz[0].v = 0;
  desenha(&f); tinta("item apagado pela folha", NV_C_GLASS_FG);
  if (falhas) return 1;
  puts("teclado_folha_tinta ok");
  return 0;
}
