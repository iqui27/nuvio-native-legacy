// Contrato do aviso de troca automatica. Exercita o corpo real da Ilha.
// O ensaio GLES mede o sinal composto, aqui se observa a chamada de desenho.
#include "nv_tokens.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { TXT_ILHA_TEXTO = 1 };
typedef uint32_t Uint32;
typedef struct {
  float x, y, w, h;
} GfxRect;
typedef void (*PonteiroFn)(int, int);
static int tv, vidro, durFonteManter, botao, texto, ponteiro, segundos;
static Uint32 agora, durFonteSkipEm, durFonteAcaoAte, toastAte;
static float alfa;

int layout_tv_ativo(void) { return tv; }
int ajustes_vidro(void) { return vidro; }
static Uint32 SDL_GetTicks(void) { return agora; }
static const char *i18n(const char *s) { return s; }
static void durFonteTentar(int i, int j) {
  (void)i;
  (void)j;
  assert(0);
}

static float plrui_botao_video(float x, float y, const char *nome, const char *icone, float f,
                               float a) {
  ++botao;
  assert(x == 48 && y == 42 && f == 1 && a == alfa);
  assert(!strcmp(nome, durFonteManter ? "Manter esta fonte (OK)" : "Tentar próxima fonte (OK)"));
  assert(!strcmp(icone, durFonteManter ? "aj_check" : "pl_layers"));
  return 300;
}

static float txt_bloco_corta(int estilo, const char *s, int r, int g, int b, float x, float y,
                             float larg, float altura, float a, int linhas) {
  char mensagem[64];
  ++texto;
  snprintf(mensagem, sizeof mensagem, "Outra fonte em %d s", segundos);
  assert(!strcmp(s, mensagem));
  assert(estilo == TXT_ILHA_TEXTO && x == 368 && y == 58 && larg == 624 && altura == 30);
  assert(linhas == 1 && a == alfa);
  if (tv && vidro) {
    assert(r == (int)(NV_C_GLASS_FG >> 24));
    assert(g == (int)(NV_C_GLASS_FG >> 16 & 255));
    assert(b == (int)(NV_C_GLASS_FG >> 8 & 255));
  } else
    assert(r == 158 && g == 157 && b == 155);
  return altura;
}

static void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn foco, PonteiroFn ativar,
                          int i, int j) {
  ++ponteiro;
  assert(x == 48 && y == 42 && w == 300 && h == 60);
  assert(!foco && ativar == durFonteTentar && !i && !j);
}

#include "prazo_player.inc"

int main(void) {
  static const float opacidades[] = {0, .25f, .50f, .90f, .91f, 1};
  static const struct {
    Uint32 t, fim, acao, aviso;
    int manter, mostrar;
  } casos[] = {
      {10000, 18000, 18000, 18000, 1, 8},       {10000, 11001, 18000, 18000, 1, 2},
      {10000, 11000, 18000, 18000, 1, 1},       {10000, 10001, 18000, 18000, 1, 1},
      {10000, 10000, 18000, 18000, 1, 0},       {10000, 9999, 18000, 18000, 1, 0},
      {UINT32_MAX - 499u, 501, 501, 501, 1, 2}, {10000, 0, 18000, 18000, 1, -1},
      {10000, 18000, 18000, 18000, 0, -1},      {10000, 0, 0, 0, 0, -1},
      {10000, 18000, 18000, 19000, 1, 8},
  };
  unsigned n = 0;
  for (tv = 0; tv <= 1; tv++)
    for (vidro = 0; vidro <= 1; vidro++)
      for (unsigned i = 0; i < sizeof opacidades / sizeof *opacidades; i++)
        for (unsigned j = 0; j < sizeof casos / sizeof *casos; j++) {
          alfa = opacidades[i];
          agora = casos[j].t;
          durFonteSkipEm = casos[j].fim;
          durFonteAcaoAte = casos[j].acao;
          toastAte = casos[j].aviso;
          durFonteManter = casos[j].manter;
          segundos = casos[j].mostrar;
          botao = texto = ponteiro = 0;
          corpoDurFonte((GfxRect){20, 30, 1000, 88}, alfa, NULL);
          assert(botao == 1 && texto == (segundos >= 0));
          assert(ponteiro == (alfa > .90f && casos[j].acao && casos[j].acao == casos[j].aviso));
          assert(durFonteSkipEm == casos[j].fim && durFonteManter == casos[j].manter);
          assert(durFonteAcaoAte == casos[j].acao && toastAte == casos[j].aviso);
          ++n;
        }
  printf("PASS prazo_player %u casos\n", n);
  return 0;
}
