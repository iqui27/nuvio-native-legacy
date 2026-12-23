// TEXTO SOBRE O ACENTO: todo tema fixo e todo acento da arte tem de dar 4,5:1
// (src/tintafoco.h). A tabela dos temas e a escolha da tinta sao as de
// src/ajustes.c, recortadas por tests/tinta_foco.sh.
#include "tintafoco.h"
#include "corviva.h"
#include "dados.h"
#include <stdio.h>
#include <string.h>

static float A[3];
static int excecaoPencil = 1;
void ajustes_acento(float *r, float *g, float *b) { *r = A[0]; *g = A[1]; *b = A[2]; }
int ajustes_foco_acento(void) { return 0; }
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raio; (void)dx; (void)dy; (void)blur; (void)cor;
}
// O cache em disco de corviva.c nao entra neste teste.
char *dados_ler(const char *nome) { return 0; }
int dados_gravar_leve(const char *nome, const char *conteudo) { return 0; }
#include "tinta_ajustes.inc"
unsigned ajustes_tinta_sobre_acento(void) { return escolherTintaAcento(A, excecaoPencil); }

static int falhas;
static void mede(const char *quem, unsigned clara) {
  unsigned t = tintafoco(clara);
  // A conta e refeita aqui, com a tinta ja misturada: a do cabecalho nao se confere sozinha.
  float k = GFX_TOK_A(t), v[3] = { GFX_TOK_RGB(t) }, c;
  for (int i = 0; i < 3; i++) v[i] = A[i] + (v[i] - A[i]) * k;
  c = corviva_contraste(A, v);
  if (c >= 4.499f) return;
  falhas++;
  printf("FALHOU: %s: tinta %08X a %.2f:1\n", quem, t, c);
}

int main(void) {
  static const unsigned CLARA[3] = { NV_C_GLASS_FG, NV_C_ACCENT_INK, NV_C_GLASS_FG_88 };
  char nome[32];
  size_t i;
  int c, r, g, b, n = 0;
  for (c = 0; c < 3; c++) {
    for (i = 0; i < sizeof TEMA_ACENTO / sizeof *TEMA_ACENTO; i++) {
      if (!TEMA_ACENTO[i].fam) continue;
      corDeHex(TEMA_ACENTO[i].fill, &A[0], &A[1], &A[2]);
      snprintf(nome, sizeof nome, "tema %d", (int)i);
      mede(nome, CLARA[c]); n++;
    }
    // Da arte: uma grade de cores do acento.
    for (r = 0; r < 256; r += 17) for (g = 0; g < 256; g += 5) for (b = 0; b < 256; b += 17) {
      A[0] = (float)r / 255.0f; A[1] = (float)g / 255.0f; A[2] = (float)b / 255.0f;
      snprintf(nome, sizeof nome, "arte %02X%02X%02X", (unsigned)r, (unsigned)g, (unsigned)b);
      if (falhas < 40) mede(nome, CLARA[c]);
      n++;
    }
  }
  // O rosa exato do Pencil e a excecao do desenho: tinta branca.
  corDeHex(NV_C_ACCENT >> 8, &A[0], &A[1], &A[2]);
  if (tintafoco(NV_C_GLASS_FG) != NV_C_ACCENT_INK) { falhas++; puts("FALHOU: o rosa do Pencil perdeu a tinta branca"); }
  // Onde a cor da prancha le, ela fica.
  A[0] = A[1] = A[2] = 0.1f;
  if (tintafoco(NV_C_GLASS_FG) != NV_C_GLASS_FG) { falhas++; puts("FALHOU: trocou a cor da prancha sem precisar"); }
  if (falhas) return 1;
  printf("tinta_foco: %d acentos ok\n", n);
  return 0;
}
