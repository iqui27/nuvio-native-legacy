// #388: a foto do perfil no rodape do menu mantem a proporcao dela (cover),
// em vez de ser esticada num quadrado.
#include "../src/menu.c"
#include <assert.h>
#include <stdio.h>

float gfx_tex_aspect_atual;
float gfx_card_forcar_cover_atual;
int ajustes_home_layout(void) { return HOME_LAYOUT_MODERNA; }
int ajustes_menu_explorar(void) { return 1; }
int ajustes_menu_guia(void) { return 1; }
int ajustes_menu_agenda(void) { return 1; }
int ajustes_menu_perfil(void) { return 1; }
int ajustes_rail_recolhida(void) { return 0; }
float gfx_escala_ui(void) { return 1.0f; }

int ajustes_menu_esportes(void) { return 1; }
int ajustes_vidro(void) { return 0; }
int layout_modo_mobile(void) { return 0; }
float gfx_escala(void) { return 1; }
float gfx_escala_ui_base(void) { return 1; }
float gfx_escala_txt(void) { return 1; }
GLuint avatar_store_textura(int indice) { return 0; }
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) { return 0; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { return (TxtLinha){0}; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  return txt_linha(e, s, r, g, b, a);
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {}

static ContaPerfil contaTeste;
static float aspectoNoDesenho = -1.0f;
static float aspectoFoto;
static GfxModo modoNoDesenho;
const ContaPerfil *perfis_item_ativo(void) { return &contaTeste; }
GLuint tex_obter_larg(const char *c, float l) { (void)c; (void)l; return 7; }
float tex_aspecto(const char *c) { (void)c; return aspectoFoto; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo m, float foco, float px, float py,
              float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)foco; (void)px; (void)py; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)ca;
  if (tex == 7) {
    aspectoNoDesenho = gfx_tex_aspect_atual;
    modoNoDesenho = m;
  }
}

int main(void) {
  char ini[5];
  inicialDe("Ana", ini, sizeof ini);
  assert(!strcmp(ini, "A"));
  inicialDe("Ágata", ini, sizeof ini);
  assert(!strcmp(ini, "Á"));
  inicialDe("李明", ini, sizeof ini);
  assert(!strcmp(ini, "李"));
  inicialDe("あい", ini, sizeof ini);
  assert(!strcmp(ini, "あ"));
  inicialDe("🎬 Cinema", ini, sizeof ini);
  assert(!strcmp(ini, "🎬"));
  inicialDe("🎬", ini, 4);
  assert(!strcmp(ini, "?"));
  inicialDe("\xe6\x9d", ini, sizeof ini);
  assert(!strcmp(ini, "?"));
  MenuGeo g = geoEm(0, 1);
  const float aspectos[] = { 16.0f / 9.0f, 9.0f / 16.0f };
  snprintf(contaTeste.avatarUrl, sizeof contaTeste.avatarUrl, "foto-retangular");
  for (unsigned i = 0; i < sizeof aspectos / sizeof aspectos[0]; i++) {
    aspectoFoto = aspectos[i];
    desenhaRodape(&g, 0, 1.0f, 0, 0);
    assert(aspectoNoDesenho == aspectoFoto);
    assert(modoNoDesenho == GFX_AVATAR);
    assert(gfx_tex_aspect_atual == 0.0f);
  }
  puts("PASS #388: avatar largo e vertical usa cover com mascara circular");
  return 0;
}
