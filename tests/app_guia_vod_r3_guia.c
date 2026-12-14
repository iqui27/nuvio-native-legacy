// Fluxo 05 Lote 6 R3 (PR #1101): o lado do Guia de tests/app_guia_vod_r3.c.
// O Guia real (guiav5ui.c) com um item de addon no inventario e o OK dado,
// para o app entrar por guiaVodEntrada -> g5ui_play -> guiaTocarVod.
// A origem do addon e local: sem rede.
#define guia_vod_origem r3g_vod_origem
#include "../src/guiav5ui.c"
#undef guia_vod_origem

const char *r3g_vod_origem(const char *source) {
  return source && source[0] ? "https://addon.invalid/manifest.json" : "";
}
// O OK num item de addon sem URL (lista de fontes assincrona).
void r3g_ok_addon(const char *id, const char *nome, int kind, int t, int e) {
  context();
  free(inventory);
  inventory = calloc(1, sizeof *inventory);
  if (!inventory) abort();
  G5Item *it = &inventory[0];
  snprintf(it->id, sizeof it->id, "%s", id);
  snprintf(it->name, sizeof it->name, "%s", nome);
  snprintf(it->source, sizeof it->source, "%s", "addon-r3");
  it->kind = kind; it->season = t; it->episode = e; it->age = -1;
  count = 1; selected = 0; playing = 1; episodes_mode = 0;
}
// O contexto que a Folha Fontes do VOD (V-19) mostra.
const char *r3g_fv_linha(void) { return v21_fv.linha; }
const char *r3g_fv_nome(void) { return v21_fv.nome; }
// O episodio de uma serie Xtream aberta pela pagina de episodios (episodes_mode).
void r3g_ok_xtream_ep(const char *id, int t, int e) {
  r3g_ok_addon(id, e == 1 ? "Piloto" : "Segundo", G5_EPISODE, t, e);
  strcpy(inventory[0].source, "xtream"); strcpy(inventory[0].url, "http://local.invalid/test");
  free(series_catalog); series_catalog = calloc(1, sizeof *series_catalog); parent_series = 0; episodes_mode = 1;
  strcpy(series_catalog->id, id); strcpy(series_catalog->source, "xtream"); strcpy(series_catalog->name, "Serie");
  series_catalog->kind = G5_SERIES;
}
void r3g_limpar_serie(void) { free(series_catalog); series_catalog = NULL; episodes_mode = 0; }
