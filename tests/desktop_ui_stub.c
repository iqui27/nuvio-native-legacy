// Dubles fracos so para o link estrito do Linux em tests/desktop_ui.sh.
// No Darwin o script usa -undefined,dynamic_lookup; no Linux o ld exige
// definicao para simbolos de funcoes mantidas que o caminho testado nunca
// chama. Se algum for chamado, o teste aborta em vez de seguir com um valor
// inventado.
#include <stdio.h>
#include <stdlib.h>

static void naoChamado(const char *nome) {
  fprintf(stderr, "desktop_ui: dublê %s chamado fora do caminho testado\n", nome);
  abort();
}
#define NAO_CHAMADO(tipo, nome) \
  __attribute__((weak)) tipo nome(void) { naoChamado(#nome); return 0; }

NAO_CHAMADO(int, ajustes_menu_esportes)
NAO_CHAMADO(int, ajustes_relogio_ligado)
NAO_CHAMADO(int, ponteiro_ok_longo)
NAO_CHAMADO(int, ajustes_home_layout)
NAO_CHAMADO(int, ajustes_largura_poster_dp)
NAO_CHAMADO(int, ajustes_rail_largura_fixa)
NAO_CHAMADO(int, ajustes_posteres_deitados)
NAO_CHAMADO(int, ajustes_amigos_estilo)
NAO_CHAMADO(int, amigosfil_convite)
__attribute__((weak)) void gfx_escala_sair(float anterior) { (void)anterior; naoChamado("gfx_escala_sair"); }
__attribute__((weak)) float gfx_escala(void) { naoChamado("gfx_escala"); return 1.0f; }
#include "text.h"
__attribute__((weak)) float txt_base_desenhada(TxtLinha l, float y) {
  (void)l; (void)y; naoChamado("txt_base_desenhada"); return 0.0f;
}
