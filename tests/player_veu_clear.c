// O VEU E A TAMPA DAS FOLHAS SOBRE O VIDEO saem mais baratos com o mesmo pixel:
//   1. veu chapado de tela cheia logo depois do furo = um clear;
//   2. camada de leitura da folha = dentro do vidro dela.
// Compara cada um com o desenho por camadas, em SDR e no fator de HDR.
#undef NDEBUG
#include "ajustes.h"
#include "gfx.h"
#include "layout.h"
#include "plrui.h"
#include "text.h"
#include "tex_cache.h"
#include "nv_tokens.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { W = 1920, H = 1080 };
static unsigned char *A, *B;
extern unsigned gfx_var_desligadas;
enum { TAB = 1u << 21 };   // PV_GRAD_TAB
static int tabelas[2];
static void ler(unsigned char *p) { glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p); }
static void inicio(void) {
  gfx_novo_quadro();
  glClearColor(0.3f, 0.2f, 0.1f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  gfx_furo((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H });
}
// Um ponto fora do caminho: derruba a tela intacta e obriga o veu por fragmentos.
static void sujar(void) { gfx_cor((GfxRect){ 0, 0, 2, 2 }, 0, 0, 0, 0, 0.02f); }
static int comparar(const char *nome, int limite, int borda) {
  int pior = 0, n = 0;
  for (int y = 4; y < H - 4; y++) for (int x = 4; x < W - 4; x++) for (int c = 0; c < 4; c++) {
    int d = abs(A[(y * W + x) * 4 + c] - B[(y * W + x) * 4 + c]);
    if (d > limite) n++;
    if (d > pior) pior = d;
  }
  printf("%s: pior diferenca %d/255, %d canais acima de %d\n", nome, pior, n, limite);
  return n <= borda;
}
static void folha(GfxRect r, int junto) {
  if (junto) plrui_folha_tampa(1.0f);
  gfx_material_tv(r, 28.0f / r.h, GFX_MAT_ILHA, 1.0f);
  plrui_folha_leitura(r, 28.0f, 1.0f);
}
typedef struct { GfxRect r; float a; } Placa;
static void placa(void *v) { const Placa *p = v; plrui_folha_tampa(p->a); plrui_material_s(p->r, 28.0f, 0, p->a, 0); plrui_folha_leitura(p->r, 28.0f, p->a); }
static void placaQuadro(Placa p, float veu, int guarda) {
  inicio();
  for (int i = 0; veu > 0.0f && i < 2; i++) gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_GLASS_ISLAND), veu);
  gfx_cena_ligada = guarda;   // 1 Android, 2 webOS
  gfx_cena_sobre_video(GFX_CENA_FOLHA, placa, &p);
  gfx_cor((GfxRect){ p.r.x + 60, p.r.y + 80, 300, 60 }, 0.3f, 1, 1, 1, 0.5f);   // uma linha por cima
}
int main(void) {
  int ok = 1;
  assert(!SDL_Init(SDL_INIT_VIDEO));
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *j = SDL_CreateWindow("veu", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(j && SDL_GL_CreateContext(j));
  layout_tela_definir(W, H); layout_modo_definir(0);
  assert(layout_tv_ativo());
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  tex_iniciar(32);
  ajustes_definir_vidro(1);
  A = malloc(W * H * 4); B = malloc(W * H * 4);
  for (int i = 0; i < 6; i++) { inicio(); folha((GfxRect){ 1100, 40, 760, 900 }, 0); }   // o vidro liga no 3o quadro
  for (int k = 0; k < 2; k++) {
    char nome[60];
    gfx_hdr_ui = k ? 0.80f : 1.0f;
    for (int v = 0; v < 3; v++) {   // 2 = dois veus, como a folha de Legendas
      const float al = v ? 0.45f : 0.90f;
      double f0, f1;
      inicio(); sujar(); f0 = gfx_fill_gpu;
      for (int i = 0; i < (v == 2 ? 2 : 1); i++) gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_GLASS_ISLAND), al);
      f0 = gfx_fill_gpu - f0; ler(A);
      inicio(); f1 = gfx_fill_gpu;
      for (int i = 0; i < (v == 2 ? 2 : 1); i++) gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_GLASS_ISLAND), al);
      f1 = gfx_fill_gpu - f1; ler(B);
      snprintf(nome, sizeof nome, "veu %.2f%s %s", al, v == 2 ? " x2" : "", k ? "HDR" : "SDR");
      ok &= comparar(nome, 1, 0);
      printf("  area pela GPU: %.2f -> %.2f tela\n", f0, f1);
      ok &= f0 > 0.99 && f1 < 0.01;
    }
    for (int v = 0; v < 2; v++) {
      GfxRect r = v ? (GfxRect){ 200, 300, 900, 420 } : (GfxRect){ 1100, 40, 760, 900 };
      int r0, r1;
      inicio(); sujar(); r0 = gfx_n_rect; folha(r, 0); r0 = gfx_n_rect - r0; ler(A);
      inicio(); sujar(); r1 = gfx_n_rect; folha(r, 1); r1 = gfx_n_rect - r1; ler(B);
      snprintf(nome, sizeof nome, "folha %d %s", v, k ? "HDR" : "SDR");
      ok &= comparar(nome, 2, 400);   // so a franja de 1 px dos cantos pode variar
      printf("  camadas: %d -> %d\n", r0, r1);
      ok &= r1 == r0 - 1;
    }
  }
  // 3. os dois degrades pretos dos controles = tabela pronta, contra a conta por ponto.
  for (int i = 0; i < 80; i++) gfx_aquecer();
  for (int k = 0; k < 8; k++) {
    static const float p4[] = { 0.0f, 0.23f, 0.58f, 1.0f }, p2[] = { 0.0f, 1.0f };
    const float a = k & 1 ? 0.37f : 1.0f, busca = k & 2 ? 0.5f : 0.0f, alt = 620.0f + 280.0f * busca;
    const unsigned c4[4] = { 0, (unsigned)(48 * a), (unsigned)(170 * a), (unsigned)(227 * a) }, c2[2] = { (unsigned)(48 * a), 0 };
    char nome[60];
    gfx_hdr_ui = k & 2 ? 0.80f : 1.0f;
    gfx_definir_efeitos_leves(k >> 2);
    gfx_aquecer(); gfx_aquecer(); gfx_aquecer();
    for (int v = 0; v < 2; v++) {
      gfx_var_desligadas = v ? 0 : TAB;
      inicio();
      gfx_degrade((GfxRect){ 0, NV_TELA_H - alt, NV_TELA_W, alt }, 0, 0, 4, p4, c4);
      gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, 220 }, 0, 0, 2, p2, c2);
      tabelas[v] = gfx_veu_tabelas(); ler(v ? B : A);
    }
    snprintf(nome, sizeof nome, "degrades %d", k);
    ok &= comparar(nome, 1, 0) && tabelas[1] == tabelas[0] + 2;
    ok &= A[(20 * W + 900) * 4 + 3] > 40;   // ha veu de verdade
  }
  gfx_hdr_ui = 1.0f; gfx_definir_efeitos_leves(0);
  // 4. a placa parada sai da copia, igual ao desenho vivo; mudar o fundo, o fator ou a
  //    placa volta ao desenho no mesmo quadro.
  for (int k = 0; k < 6; k++) {
    Placa p = { k & 1 ? (GfxRect){ 200, 300, 900, 420 } : (GfxRect){ 1100, 40, 760, 900 }, 1.0f };
    const float veu = k < 2 ? 0.0f : 0.45f;
    char nome[60]; int usos; double f0, f1;
    gfx_hdr_ui = k & 4 ? 0.80f : 1.0f;
    for (int i = 0; i < 5; i++) placaQuadro(p, veu, 0);
    placaQuadro(p, veu, 0); f0 = gfx_fill_gpu; ler(A);   // o quadro novo zera a conta
    for (int i = 0; i < 5; i++) placaQuadro(p, veu, 1 + (k & 1));
    usos = gfx_cena_usos; placaQuadro(p, veu, 1 + (k & 1)); f1 = gfx_fill_gpu; ler(B);
    snprintf(nome, sizeof nome, "placa parada %d", k);
    ok &= comparar(nome, 0, 0) && gfx_cena_usos == usos + 1 && f1 < f0 * 0.6;
    printf("  area pela GPU: %.2f -> %.2f tela\n", f0, f1);
    for (int m = 0; m < 3; m++) {
      Placa q = p; float v = veu; const float h = gfx_hdr_ui;
      if (m == 0) q.a = 0.6f; else if (m == 1) v = 0.7f; else gfx_hdr_ui = 0.9f;
      for (int i = 0; i < 5; i++) placaQuadro(p, veu, 1 + (k & 1));
      usos = gfx_cena_usos; placaQuadro(q, v, 1 + (k & 1)); ler(B);
      int fora = gfx_cena_usos == usos;
      placaQuadro(q, v, 0); ler(A);
      snprintf(nome, sizeof nome, "  mudou %s", m == 0 ? "a placa" : m == 1 ? "o veu" : "o fator");
      ok &= comparar(nome, 0, 0) && (fora || m == 2);
      gfx_hdr_ui = h;
    }
  }
  gfx_cena_ligada = 0;
  // Fora do video o vidro desfoca o fundo: a tampa fica como camada propria.
  gfx_hdr_ui = 1.0f;
  gfx_novo_quadro(); glClearColor(0.3f, 0.2f, 0.1f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  { int r0 = gfx_n_rect; folha((GfxRect){ 200, 300, 900, 420 }, 1); printf("fora do video: %d camadas\n", gfx_n_rect - r0); ok &= gfx_n_rect - r0 >= 3; }
  assert(glGetError() == GL_NO_ERROR);
  puts(ok ? "PASS" : "FAIL");
  return !ok;
}
