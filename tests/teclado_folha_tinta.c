// A TECLA EM FOCO TEM TINTA ESCURA. O teclado da folha desenha a propria luz
// (tefFoco), e a folha nao pode trocar a tinta dela por nao achar luz ali. As tres
// funcoes do teclado saem de src/teclado_folha.inc; ver tests/teclado_folha_tinta.sh.
#include "folhatv.h"
#include "teclado_tinta.inc"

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
static void anota(void);
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; anota(); nTexto++; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  (void)l; (void)x; (void)y; (void)a;
  visto[0] = r; visto[1] = g; visto[2] = b; anota(); nTexto++;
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
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) { return 0; }
int ponteiro_ativo(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_vidro_contorno(void) { return 0; }
// A pose com que cada texto foi desenhado.
static GfxTransforma tr = { 0, 0, 0, 1, 0, 0 };
static struct { float s, dx, dy; } posto[8];
GfxTransforma gfx_transforma_ler(void) { return tr; }
void gfx_transforma_por(GfxTransforma t) { tr = t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) { tr = (GfxTransforma){ 1, cx, cy, s, dx, dy }; }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { (void)e; (void)f; return (int)strlen(s) * 12; }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { return (GfxRecorteAnt){0}; }

static void anota(void) { if (nTexto < 8) { posto[nTexto].s = tr.s; posto[nTexto].dx = tr.dx; posto[nTexto].dy = tr.dy; } }

static int falhas;
static void certo(const char *caso, int ok) { if (!ok) { falhas++; printf("FALHOU: %s: s %.3f/%.3f dx %.2f/%.2f dy %.2f\n", caso, posto[0].s, posto[1].s, posto[0].dx, posto[1].dx, posto[1].dy); } }
static void tinta(const char *caso, unsigned quer) {
  float d = fabsf(visto[0] - GFX_TOK_R(quer)) + fabsf(visto[1] - GFX_TOK_G(quer)) + fabsf(visto[2] - GFX_TOK_B(quer));
  if (nTexto == 1 && d < 0.02f) return;
  falhas++;
  printf("FALHOU: %s: %d texto(s), tinta %.2f %.2f %.2f, esperado %08X\n", caso, nTexto, visto[0], visto[1], visto[2], quer);
}
static void desenha(const Folha *f) { nTexto = 0; tfCenaDesenhar(f, &f->cena[f->at], 0, 0, 1, 0, 1, 900, TF_PARADA); }

int main(void) {
  static Folha f;
  GfxRect tecla = { 100, 200, 82, 82 };
  TfCena *c;
  // A tecla acesa pelo teclado: a letra escura fica escura.
  c = tfMontar(&f, 1, 0, TF_TECLADO, "Titulo", 0);
  tefFoco(c, TFF_TECLA, tecla, 14, 1);
  tfTexto(c, 0, "a", 141, 241, 0, NV_C_OSK_FOCUS_INK, TF_CEN);
  desenha(&f); tinta("tecla em foco", NV_C_OSK_FOCUS_INK);
  // A tecla em repouso continua clara.
  c = tfMontar(&f, 1, 0, TF_TECLADO, "Titulo", 0);
  tefFoco(c, TFF_TECLA, tecla, 14, 1);
  tfTexto(c, 0, "b", 235, 241, 0, NV_C_GLASS_FG, TF_CEN);
  desenha(&f); tinta("tecla em repouso", NV_C_GLASS_FG);
  // Nas outras folhas a tinta segue a luz da folha, acesa e apagada.
  c = tfMontar(&f, 2, 0, TF_LISTA, "Titulo", 0);
  tfTexto(c, 0, "c", 141, 241, 0, NV_C_GLASS_FG, TF_CEN);
  f.luz[0].r = tecla; f.luz[0].tipo = TFF_BRANCO; f.luz[0].v = 1;
  desenha(&f); tinta("item aceso pela folha", NV_C_OSK_FOCUS_INK);
  c = tfMontar(&f, 2, 0, TF_LISTA, "Titulo", 0);
  tfTexto(c, 0, "c", 141, 241, 0, NV_C_OSK_FOCUS_INK, TF_CEN);
  f.luz[0].v = 0;
  desenha(&f); tinta("item apagado pela folha", NV_C_GLASS_FG);
  // O botao em foco cresce com o rotulo dentro, chega do lado da seta e abre espaco.
  { static Folha g;
    int i;
    anim_dt_quadro = 1.0f / 60.0f;
    #define DOIS(foco) do { c = tfMontar(&g, 3, 0, TF_LISTA, "Titulo", 0); \
      tfBotao(c, 32, 84, 200, TF_BOTAO_H, "Um", NULL, TFF_BRANCO, (foco) == 0, 1, NULL, NULL, 0, 0); \
      tfBotao(c, 244, 84, 200, TF_BOTAO_H, "Dois", NULL, TFF_BRANCO, (foco) == 1, 1, NULL, NULL, 1, 0); \
      tfPainelPronto(&g, 300); } while (0)
    #define ANDA(n) for (i = 0; i < (n); i++) { anim_quadro_id++; foco_toque_passo(anim_dt_quadro); tfPainelAtualizar(&g, anim_dt_quadro); desenha(&g); }
    DOIS(0); ANDA(30);
    certo("o foco cresce e o vizinho abre 5 px", fabsf(posto[0].s - 1.06f) < 0.001f && posto[1].s == 1 && fabsf(posto[1].dx - 5) < 0.1f);
    DOIS(1); ANDA(1);
    certo("chega da esquerda", posto[1].dx < 0 && posto[1].s < 1.02f);
    ANDA(40);
    certo("assenta", fabsf(posto[1].s - 1.06f) < 0.001f && fabsf(posto[1].dx) < 0.1f && fabsf(posto[0].dx + 5) < 0.1f && fabsf(posto[1].dy + 2.5f) < 0.05f);
    tfSeta(&g, SDLK_RIGHT); DOIS(1); ANDA(3);
    certo("cede na ponta", posto[1].dx > 1 && posto[1].dx < 6);
    ANDA(40);
    tfSeta(&g, SDLK_LEFT); DOIS(0); ANDA(1);
    certo("a seta que andou nao bate na ponta", posto[0].dx > 0);
    ANDA(40);
    foco_toque_tecla(1); ANDA(5);
    certo("afunda no OK", posto[0].s < 1);
    foco_toque_tecla(0); }
  // A linha larga nao cresce.
  { static Folha g;
    int i;
    c = tfMontar(&g, 4, 0, TF_LISTA, "Titulo", 0);
    tfFoco(c, TFF_LINHA, (GfxRect){ 32, 84, TF_LISTA - 64, 72 }, TF_R_LINHA);
    tfTexto(c, 0, "linha", 52, 120, 0, NV_C_GLASS_FG, TF_ESQ);
    tfPainelPronto(&g, 300); ANDA(30);
    certo("linha larga parada", posto[0].s == 1 && posto[0].dy == 0); }
  if (falhas) return 1;
  puts("teclado_folha_tinta ok");
  return 0;
}
