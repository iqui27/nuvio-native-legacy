#define corviva_contraste medirContraste
#include "../src/ajustes.c"
#undef corviva_contraste
#include <assert.h>

float corviva_contraste(const float a[3], const float b[3]);
static int medicoes;

float medirContraste(const float a[3], const float b[3]) {
  medicoes++;
  return corviva_contraste(a, b);
}

static void conferirTinta(const char *nome, unsigned fundo, unsigned esperada) {
  float rgb[3], tinta[3], fill[3];
  unsigned escolhida = ajustes_tinta_sobre_acento();
  ajustes_acento(&rgb[0], &rgb[1], &rgb[2]);
  corDeHex(fundo, &fill[0], &fill[1], &fill[2]);
  corDeHex(escolhida, &tinta[0], &tinta[1], &tinta[2]);
  float contraste = corviva_contraste(rgb, tinta);
  printf("%s  #%06X → #%06X  %.3f:1\n", nome, fundo, escolhida, contraste);
  assert(!memcmp(rgb, fill, sizeof rgb));
  assert(escolhida == esperada);
  assert(contraste >= 4.5f);
}

static void mudarDinamico(unsigned fundo) {
  corDeHex(fundo, &nv_acento_viva[0], &nv_acento_viva[1], &nv_acento_viva[2]);
}

int main(void) {
  const unsigned escura = NV_C_ACCENT_INK >> 8, clara = NV_C_TEXT_PRIMARY >> 8;
  float fundo[3], tintaEscura[3], tintaClara[3], neutra[3] = { 0, 0, 0 };
  int fixos = 0;
  corDeHex(escura, &tintaEscura[0], &tintaEscura[1], &tintaEscura[2]);
  corDeHex(clara, &tintaClara[0], &tintaClara[1], &tintaClara[2]);
  for (int tema = 0; tema < AJ_N_TEMAS_OPC; tema++) {
    if (!TEMA_ACENTO[tema].fam) continue;
    valor[AJ_TEMA] = tema;
    unsigned fill = TEMA_ACENTO[tema].fill;
    corDeHex(fill, &fundo[0], &fundo[1], &fundo[2]);
    unsigned esperada = corviva_contraste(fundo, tintaEscura) >= 4.5f ? escura : clara;
    if (tema == 2 || tema == 6) assert(esperada == clara);
    conferirTinta(V_TEMA[tema], fill, esperada);
    fixos++;
  }
  assert(fixos == 18);
  int antes = medicoes;
  valor[AJ_TEMA] = 0;
  conferirTinta("Branco novamente", TEMA_ACENTO[0].fill, escura);
  assert(medicoes == antes);

  valor[AJ_TEMA] = AJ_TEMA_DINAMICA;
  mudarDinamico(NV_C_ACCENT >> 8);
  conferirTinta("Da arte, acento padrão do Pencil", NV_C_ACCENT >> 8, escura);
  assert(medicoes > antes);
  antes = medicoes;
  conferirTinta("Da arte, mesmo RGB", NV_C_ACCENT >> 8, escura);
  valor[AJ_TEMA] = AJ_TEMA_IMERSIVA;
  conferirTinta("Imersiva, mesmo RGB", NV_C_ACCENT >> 8, escura);
  assert(medicoes == antes);

  mudarDinamico(TEMA_ACENTO[2].fill);
  conferirTinta("Imersiva, novo RGB", TEMA_ACENTO[2].fill, clara);
  assert(medicoes > antes);
  antes = medicoes;
  mudarDinamico(NV_C_ACCENT >> 8);
  conferirTinta("Imersiva, retorno ao RGB inicial", NV_C_ACCENT >> 8, escura);
  assert(medicoes > antes);

  mudarDinamico(0x777777u);
  assert(corviva_contraste(nv_acento_viva, tintaEscura) < 4.5f);
  assert(corviva_contraste(nv_acento_viva, tintaClara) < 4.5f);
  assert(corviva_contraste(nv_acento_viva, neutra) > corviva_contraste(nv_acento_viva, tintaClara));
  conferirTinta("Imersiva, fallback neutro", 0x777777u, 0);
  assert(ajustes_tinta_preenchimento(18, 255) == 0);
  valor[AJ_TEMA] = AJ_TEMA_SEGURO;
  conferirTinta("Reserva do perfil seguro", TEMA_ACENTO[AJ_TEMA_RESERVA].fill, clara);

  valor[AJ_TEMA] = AJ_TEMA_TEXTURA;
  mudarDinamico(NV_C_ACCENT >> 8);
  nv_textura_viva.ok = 1;
  nv_textura_viva.tintaBranca = 1;
  texturaLigada = 0;
  assert(ajustes_tinta_preenchimento(18, 255) == escura);
  texturaLigada = 1;
  assert(ajustes_tinta_sobre_acento() == escura);
  assert(ajustes_tinta_preenchimento(18, 255) == clara);
  nv_textura_viva.tintaBranca = 0;
  assert(ajustes_tinta_preenchimento(20, 255) == GFX_CINZA_RGB(20));
  nv_textura_viva.ok = 0;
  assert(ajustes_tinta_preenchimento(20, 255) == escura);
  puts("Textura: tinta do recorte preservada e acento liso cobre a ausência de recorte");
  puts("ajustes_acento: 18 fixos, padrão do Pencil, cache dinâmico e fallback OK");
  return 0;
}
