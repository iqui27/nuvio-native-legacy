// Retomar pela Ilha: o modal recolhe no OK, e o app so consome o pedido depois.
// A capa de onde o player cresce tem de sobreviver ate la, e so ate la.
// Fixture puro: sem renderer, TV, disco ou rede.
#include "../src/ilha.c"
#include <assert.h>
#include <stdio.h>

int layout_modo_mobile(void) { return 0; }   // TV

static void abrir(int qual) {
  modalAberto = 1; modalAviso = 0; modalAtividade = 0; modalQual = qual; modalFoco = 0;
  ultRect = (GfxRect){ 600.0f, 40.0f, 720.0f, 360.0f }; ultRectOk = 1;
}

int main(void) {
  float x = 0, y = 0, w = 0, h = 0;
  IlhaCartao c;
  int qual = -1;

  abrir(ILHA_VIVO);
  acionar(0);
  ultRect = (GfxRect){ 900.0f, 20.0f, 120.0f, 48.0f };   // a Ilha ja encolheu
  assert(!ilha_modal_aberto());
  assert(ilha_pediu(&c, &qual) == ILHA_PEDIU_TOCAR && qual == ILHA_VIVO);
  assert(ilha_vivo_capa_rect(&x, &y, &w, &h));
  assert(x == 628.0f && y == 128.0f && w == 168.0f && h == 96.0f);
  ilha_modal_fechar(1);
  assert(!ilha_vivo_capa_rect(&x, &y, &w, &h));

  // Detalhes e o cartao de estreia nao tem capa de onde crescer.
  abrir(ILHA_VIVO);
  acionar(1);
  assert(ilha_pediu(NULL, NULL) == ILHA_PEDIU_DETALHES && !ilha_vivo_capa_rect(&x, &y, &w, &h));
  abrir(ILHA_ESTREIA);
  acionar(0);
  assert(ilha_pediu(NULL, NULL) == ILHA_PEDIU_TOCAR && !ilha_vivo_capa_rect(&x, &y, &w, &h));
  puts("ilha_retomar_capa: OK");
  return 0;
}
