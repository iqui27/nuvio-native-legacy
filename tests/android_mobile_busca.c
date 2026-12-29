#include "../src/busca.c"
#include <assert.h>

float nv_layout_w = 1080, nv_layout_h = 2264, nv_inset_b;
static int modoTeclado, pedidos, digitando;

int layout_modo_mobile(void) { return 1; }
float gfx_escala(void) { return 1; }
float gfx_escala_tela_txt(void) { return 1; }
float android_mobile_dp(void) { return 2.625f; }
int st_ime_disponivel(void) { return 1; }
int st_abre_sozinho(void) { return 1; }
int st_teclado_modo(void) { return modoTeclado; }
int st_dono(void) { return digitando ? ST_BUSCA : ST_DONO_NENHUM; }
int st_estado(void) { return digitando ? ST_DIGITANDO : ST_PARADO; }
int st_ime_abrir(int dono, const char *texto, int maximo) {
  assert(dono == ST_BUSCA && strcmp(texto, "Fallout") == 0 && maximo == BU_MAX_CONSULTA - 1);
  ++pedidos;
  digitando = 1;
  return 1;
}

int main(void) {
  strcpy(consulta, "Fallout");
  for (modoTeclado = 0; modoTeclado <= 2; ++modoTeclado) {
    painel = 1;
    pedidos = 0;
    assert(!busca_android_editando());
    assert(retAreaBase() == nv_layout_h - android_nav_reserva());
    retCampo(1, 0);
    assert(busca_android_editando() && painel == 0);
    assert(pedidos == (modoTeclado != 1));
    assert(retTec == (modoTeclado == 1));
    assert(campoFoco == (modoTeclado != 1));
    nv_layout_w = 2264; nv_layout_h = 1080;
    assert(busca_android_editando() == (modoTeclado != 1));
    nv_layout_w = 1080; nv_layout_h = 2264;
    assert(strcmp(consulta, "Fallout") == 0);
    retTec = digitando = 0;
  }
  puts("android_mobile_busca: PASS");
}
