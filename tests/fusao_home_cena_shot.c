// A fusao do fundo na HOME DE VERDADE: a tela da Dinamica (homelayouts_shot.c), repetindo o
// mesmo quadro com o fundo e a arte em passadas separadas, na fusao antiga e na seletiva.
// Conta em que quadros a fusao aparece e grava o pior deles. Ver o .sh.
#include "../src/gfx.c"
#include "../src/home.h"
// O relogio de todo o app (-DSDL_GetTicks=cenaTicks no .sh): parado enquanto o quadro repete.
static Uint32 relogioParado;
Uint32 cenaTicks(void) { return relogioParado ? relogioParado : (Uint32)SDL_GetTicks64(); }
static void cenaDesenhar(Uint32 agora);
#define home_desenhar cenaDesenhar
#include "homelayouts_shot.c"
#undef home_desenhar

enum { SEPARADA, ANTIGA, SELETIVA, CONTROLE, N_MODO };
static unsigned char quadro[N_MODO][1080][1920][4];
static int total, fundidos, estaveis, picoCena[N_MODO], piorAntes = -1;
static long excCena[N_MODO];

static void salvar(const char *nome, int m) {
  char cam[900];
  unsigned char *linha = malloc(1920 * 1080 * 4);
  assert(linha);
  for (int y = 0; y < 1080; y++) memcpy(linha + (size_t)y * 1920 * 4, quadro[m][1079 - y], 1920 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(linha, 1920, 1080, 32, 1920 * 4, SDL_PIXELFORMAT_RGBA32);
  snprintf(cam, sizeof cam, "%s/%s.png", getenv("NV_CENA_DIR"), nome);
  assert(s && IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s);
  free(linha);
}
static void cenaDesenhar(Uint32 agora) {
  unsigned az = azulQuadro;
  home_desenhar(agora);
  total++;
  if (gfx_fill_modo[GFX_LUZ_DIN] < .5) return;
  fundidos++;
  relogioParado = cenaTicks();
  GLuint prog = progs[GFX_LUZ_DIN].prog;
  int falhou = luzDinFalhou;
  for (int m = 0; m < N_MODO; m++) {
    int sep = m == SEPARADA || m == CONTROLE;
    gfx_ambiente_descarregar();
    memset(gfx_fill_modo, 0, sizeof gfx_fill_modo);
    gfx_n_rect = 0;
    azulQuadro = az;
    fusaoCustoAntiga = m != SELETIVA;
    if (sep) { progs[GFX_LUZ_DIN].prog = 0; luzDinFalhou = 1; }
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    gfx_ambiente(1.0f);
    home_desenhar(agora);
    gfx_ambiente_descarregar();
    if (sep) { progs[GFX_LUZ_DIN].prog = prog; luzDinFalhou = falhou; }
    if (!sep) prog = progs[GFX_LUZ_DIN].prog, falhou = luzDinFalhou;
    assert((gfx_fill_modo[GFX_LUZ_DIN] < .5) == sep);
    glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, quadro[m]);
  }
  fusaoCustoAntiga = 0;
  relogioParado = 0;
  int p[N_MODO] = {0};
  long e[N_MODO] = {0};
  for (int m = 1; m < N_MODO; m++)
    for (int i = 0; i < 1920 * 1080 * 4; i++) {
      int d = abs(((unsigned char *)quadro[m])[i] - ((unsigned char *)quadro[0])[i]);
      if (d > p[m]) p[m] = d;
      if (d > 2) e[m]++;
    }
  if (p[CONTROLE]) printf("[cena] quadro %d instavel: controle=%d canais>2=%ld\n", total, p[CONTROLE], e[CONTROLE]);
  if (p[CONTROLE]) return;   // algo se mexeu entre as repeticoes: a diferenca nao seria so da fusao
  estaveis++;
  for (int m = 0; m < N_MODO; m++) { if (p[m] > picoCena[m]) picoCena[m] = p[m]; excCena[m] += e[m]; }
  if (p[ANTIGA] > piorAntes) {
    piorAntes = p[ANTIGA];
    salvar("cena-separada", SEPARADA); salvar("cena-antes", ANTIGA); salvar("cena-depois", SELETIVA);
    // A diferenca para a referencia, 60 vezes.
    for (int m = ANTIGA; m <= SELETIVA; m++) for (int i = 0; i < 1920 * 1080 * 4; i++) {
      unsigned char *a = (unsigned char *)quadro[m] + i;
      int d = abs(*a - ((unsigned char *)quadro[0])[i]) * 60;
      *a = i % 4 == 3 ? 255 : (unsigned char)(d > 255 ? 255 : d);
    }
    salvar("cena-antes-diferenca-60x", ANTIGA); salvar("cena-depois-diferenca-60x", SELETIVA);
  }
}
__attribute__((destructor)) static void resumo(void) {
  printf("[cena] quadros=%d com fusao=%d estaveis=%d | antiga pico=%d canais>2=%ld | seletiva pico=%d canais>2=%ld\n",
         total, fundidos, estaveis, picoCena[ANTIGA], excCena[ANTIGA], picoCena[SELETIVA], excCena[SELETIVA]);
}
