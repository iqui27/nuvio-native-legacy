#include "../src/menu.c"
#include <assert.h>

static float dpTeste, escalaTeste;
static int mobileTeste, guiaTeste, listaTeste, editandoTeste, menuPedidos, total;
static GfxRect painelTeste, alvosTeste[5];
static int opcoesTeste[5];
float nv_layout_w, nv_layout_h;

int layout_modo_mobile(void) { return mobileTeste; }
int vertudo_aberta(void) { return listaTeste; }
int busca_android_editando(void) { return editandoTeste; }
int ajustes_home_layout(void) { return HOME_LAYOUT_DINAMICA; }
int ajustes_menu_topo(void) { return 0; }
int ajustes_menu_guia(void) { return guiaTeste; }
int ajustes_menu_perfil(void) { return 1; }
int ajustes_menu_agenda(void) { return 1; }
int ajustes_menu_esportes(void) { return 1; }
int ajustes_menu_explorar(void) { return 1; }
int home_streaming_barra(const int **pastas) { *pastas = NULL; return 0; }
float android_mobile_dp(void) { return dpTeste; }
float gfx_escala_txt(void) { return 1; }
float gfx_escala_ui_base(void) { return escalaTeste; }
float gfx_escala(void) { return menuEscala(); }
void ponteiro_borda_ativar(void) { ++menuPedidos; }
float ajustes_acento_tinta(float *red, float *green, float *blue) {
  *red = .2f; *green = .4f; *blue = .6f;
  return 1;
}
void gfx_cor(GfxRect rect, float radius, float red, float green, float blue, float alpha) {
  assert(red == .2f && green == .4f && blue == .6f);
}
void gfx_icone(GfxRect rect, const char *nome, float red, float green, float blue, float alpha) {
  assert(rect.w > 0 && rect.h > 0 && nome[0]);
}
void gfx_vidro_ou_solido(GfxRect rect, float radius, float density, float alpha,
                         float red, float green, float blue, float opacity) {
  painelTeste = rect;
}
void ponteiro_alvo(float left, float top, float width, float height,
                   PonteiroFn hover, PonteiroFn tap, int opcao, int origem) {
  assert(total < 5 && !hover && tap == androidNavEscolher && origem == destino);
  alvosTeste[total] = (GfxRect){left, top, width, height};
  opcoesTeste[total++] = opcao;
}

static void conferir(float largura, float altura, float densidade, float escala) {
  const float menor = fminf(largura, altura);
  nv_layout_w = NV_TELA_BASE_H * largura / menor;
  nv_layout_h = NV_TELA_BASE_H * altura / menor;
  dpTeste = NV_TELA_BASE_H / floorf(menor / densidade);
  escalaTeste = escala;
  total = 0;
  assert(androidNavDesenhar());
  assert(total == (guiaTeste ? 5 : 4));
  assert(opcoesTeste[0] == MENU_INICIO && opcoesTeste[1] == MENU_BUSCAR);
  assert(opcoesTeste[2] == MENU_BIBLIOTECA && opcoesTeste[total - 1] == MENU_N);
  if (guiaTeste) assert(opcoesTeste[3] == MENU_GUIA);
  assert(painelTeste.x >= 0 && painelTeste.y >= 0);
  assert(painelTeste.x + painelTeste.w <= NV_TELA_W && painelTeste.y + painelTeste.h <= NV_TELA_H);
  if (altura > largura) assert(painelTeste.y >= NV_TELA_H - android_nav_reserva() / gfx_escala());
  else assert(painelTeste.x + painelTeste.w <= android_nav_reserva() / gfx_escala());
  for (int indice = 0; indice < total; ++indice) {
    GfxRect item = alvosTeste[indice];
    assert(fminf(item.w, item.h) * gfx_escala() / dpTeste >= 47.99f);
    assert(item.x >= painelTeste.x && item.y >= painelTeste.y);
    assert(item.x + item.w <= painelTeste.x + painelTeste.w && item.y + item.h <= painelTeste.y + painelTeste.h);
    if (indice) {
      GfxRect anterior = alvosTeste[indice - 1];
      if (altura > largura) assert(item.x >= anterior.x + anterior.w - .01f);
      else assert(item.y >= anterior.y + anterior.h - .01f);
    }
  }
}

int main(void) {
  mobileTeste = 1;
  destino = MENU_INICIO;
  for (guiaTeste = 0; guiaTeste <= 1; ++guiaTeste) {
    conferir(1080, 2264, 2.625f, 1);
    conferir(2264, 1080, 2.625f, .9f);
    conferir(2076, 2096, 2.4375f, 1);
    conferir(2152, 2018, 2.4375f, .8f);
  }
  androidNavEscolher(MENU_BUSCAR, MENU_INICIO);
  assert(menu_destino() == MENU_BUSCAR && menu_mudou_destino() && menu_escolheu());
  total = 0;
  editandoTeste = 1;
  assert(androidNavDesenhar() && total == 0);
  editandoTeste = 0;
  assert(androidNavDesenhar() && total > 0);
  androidNavEscolher(MENU_INICIO, MENU_INICIO);
  assert(!menu_escolheu());
  androidNavEscolher(MENU_N, MENU_BUSCAR);
  assert(menuPedidos == 1);
  listaTeste = 1;
  assert(!androidNavDesenhar());
  listaTeste = 0;
  mobileTeste = 0;
  assert(!androidNavDesenhar());
  androidNavEscolher(MENU_INICIO, MENU_BUSCAR);
  assert(menu_destino() == MENU_BUSCAR && !menu_escolheu());
  puts("android_mobile_nav: PASS");
}
