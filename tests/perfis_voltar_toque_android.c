// PR #1102 R3: Android TV e Android Mobile compartilham o binario nativo
// (-DNV_ANDROID -DNV_TOUCH_UI), onde ponteiro_tem_toque() vale 1 sempre. A
// pilula «Voltar» por toque do PIN e do editor de perfis so pode existir no
// layout mobile; no layout de TV (NUVIO_INTERFACE_AUTO=0) nao ha pilula.
// Usa o ponteiro.c e o layout.c reais, sem stubs de decisao.
#include <assert.h>
#include <stdio.h>
#include "layout.h"
#include "ponteiro.h"
#include "perfis_ui.h"

float gfx_opacidade_grupo = 1;
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
float gfx_escala(void) { return 1; }
void gfx_sem_recorte(void) {}

int main(void) {
  // Android TV (NUVIO_INTERFACE_AUTO=0): toque "disponivel", layout de TV.
  layout_modo_definir(layout_modo_resolver(2, 0));
  assert(ponteiro_tem_toque() == 1);
  assert(layout_tv_ativo() == 1 && layout_modo_mobile() == 0);
  assert(perfis_ui_voltar_toque_ativo() == 0);
  layout_modo_definir(layout_modo_resolver(0, 1));
  assert(perfis_ui_voltar_toque_ativo() == 0);

  // Android Mobile/Dobravel e iOS (NUVIO_INTERFACE_AUTO=1): layout mobile.
  layout_modo_definir(layout_modo_resolver(2, 1));
  assert(ponteiro_tem_toque() == 1);
  assert(layout_tv_ativo() == 0 && layout_modo_mobile() == 1);
  assert(perfis_ui_voltar_toque_ativo() == 1);
  layout_modo_definir(layout_modo_resolver(1, 0));
  assert(perfis_ui_voltar_toque_ativo() == 1);

  // Sem toque nenhum dedo chegou: nada, mesmo no layout mobile.
  ponteiro_teste_toque(0);
  assert(perfis_ui_voltar_toque_ativo() == 0);
  layout_modo_definir(0);
  puts("perfis_voltar_toque_android: ok");
  return 0;
}
