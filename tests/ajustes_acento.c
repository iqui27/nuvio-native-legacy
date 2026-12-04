#define corviva_contraste medirContraste
#include "../src/ajustes.c"
#undef corviva_contraste
#include "../src/login.c"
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
  {
    float principal[3], secundaria[3], esperado[3];
    loginAcentoFocado(rgb[0], rgb[1], rgb[2], 1, &principal[0], &principal[1], &principal[2]);
    loginAcentoFocado(rgb[0], rgb[1], rgb[2], 0, &secundaria[0], &secundaria[1], &secundaria[2]);
    corDeHex(fundo, &esperado[0], &esperado[1], &esperado[2]);
    assert(!memcmp(principal, esperado, sizeof esperado));
    if (fundo == (NV_C_ACCENT >> 8)) {
      float contrasteSecundario;
      corDeHex(LG_ACCENT_SECUNDARIO >> 8, &esperado[0], &esperado[1], &esperado[2]);
      corDeHex(tintaFocoLogin(), &tinta[0], &tinta[1], &tinta[2]);
      assert(tintaFocoLogin() == GFX_CINZA_RGB(255));
      contrasteSecundario = corviva_contraste(secundaria, tinta);
      printf("Login secundário branco  #%06X → #%06X  %.3f:1\n",
             LG_ACCENT_SECUNDARIO >> 8, tintaFocoLogin(), contrasteSecundario);
      assert(contrasteSecundario >= 4.5f);
    }
    assert(!memcmp(secundaria, esperado, sizeof esperado));
  }
  if (fundo == (NV_C_ACCENT >> 8)) {
    assert(escolhida == GFX_CINZA_RGB(255));
    assert(contraste >= 3.0f && contraste < 4.5f);
  } else assert(contraste >= 4.5f);
}

static void mudarDinamico(unsigned fundo) {
  corDeHex(fundo, &nv_acento_viva[0], &nv_acento_viva[1], &nv_acento_viva[2]);
}

int main(void) {
  const unsigned escura = NV_C_GLASS_BG >> 8, clara = GFX_CINZA_RGB(255);
  const unsigned claro = TEMA_ACENTO[0].fill, rosa = NV_C_ACCENT >> 8;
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
  mudarDinamico(claro);
  conferirTinta("Da arte, acento claro", claro, escura);
  assert(medicoes > antes);
  antes = medicoes;
  conferirTinta("Da arte, mesmo RGB", claro, escura);
  valor[AJ_TEMA] = AJ_TEMA_IMERSIVA;
  conferirTinta("Imersiva, mesmo RGB", claro, escura);
  assert(medicoes == antes);

  mudarDinamico(TEMA_ACENTO[2].fill);
  conferirTinta("Imersiva, novo RGB", TEMA_ACENTO[2].fill, clara);
  assert(medicoes > antes);
  antes = medicoes;
  mudarDinamico(claro);
  conferirTinta("Imersiva, retorno ao RGB inicial", claro, escura);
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
  mudarDinamico(claro);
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

  valor[AJ_TEMA] = AJ_TEMA_DINAMICA;
  mudarDinamico(rosa);
  conferirTinta("Da arte, rosa exato do Pencil", rosa, clara);
  mudarDinamico(claro);
  assert(ajustes_acento_entrada(1) == 0);
  conferirTinta("Entrada sem perfil, rosa do Pencil", rosa, clara);
  assert(ajustes_tinta_foco() == 255);
  assert(ajustes_tinta_preenchimento(18, 255) == clara);
  valor[AJ_TEMA] = 0;
  conferirTinta("Entrada com tema Branco", claro, escura);
  assert(ajustes_tinta_foco() == 18);
  assert(ajustes_acento_entrada(0) == 1);
  puts("ajustes_acento: 18 fixos, exceção do rosa, cache dinâmico e fallback OK");
  return 0;
}
