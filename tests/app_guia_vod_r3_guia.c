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
// Um filme de addon cuja escolha «Recomecar» saiu do cartao Continuar
// assistindo. Usa a propria rotina do menu para atravessar o caminho real do Guia.
void r3g_cw_recomecar_movie(const char *id, const char *nome) {
  r3g_ok_addon(id, nome, G5_MOVIE, 0, 0);
  vod_size = 0; vod_rows = 0;
  memset(&v21_cw_menu, 0, sizeof v21_cw_menu);
  v21_cw_menu.ativo = 1; v21_cw_menu.pos = 0; v21_cw_menu.kind = G5_MOVIE;
  v21_cw_menu.prof = profile; v21_cw_menu.ger = catalog_generation;
  v21_chave_progresso(&inventory[0], v21_cw_menu.chave, sizeof v21_cw_menu.chave);
  snprintf(v21_cw_menu.id, sizeof v21_cw_menu.id, "%s", inventory[0].id);
  snprintf(v21_cw_menu.source, sizeof v21_cw_menu.source, "%s", inventory[0].source);
  v21_cw_menu_executar(1);
}
// Recomecar numa serie ainda sem episodios carregados: o menu entra na pagina,
// mas nenhum playback existe nos quadros da carga.
void r3g_cw_recomecar_series(const char *id, const char *nome, int t, int e) {
  char cid[64];
  r3g_ok_addon(id, nome, G5_SERIES, 0, 0);
  playing = 0;
  vod_size = 0; vod_rows = 0;
  memset(&v21_cw_menu, 0, sizeof v21_cw_menu);
  v21_cw_menu.ativo = 1; v21_cw_menu.pos = 0; v21_cw_menu.kind = G5_SERIES;
  v21_cw_menu.t = t; v21_cw_menu.e = e;
  v21_cw_menu.prof = profile; v21_cw_menu.ger = catalog_generation;
  prog_content_id(cid, sizeof cid, id, NULL, NULL);
  prog_chave(v21_cw_menu.chave, sizeof v21_cw_menu.chave, cid, t, e);
  snprintf(v21_cw_menu.id, sizeof v21_cw_menu.id, "%s", inventory[0].id);
  snprintf(v21_cw_menu.source, sizeof v21_cw_menu.source, "%s", inventory[0].source);
  v21_cw_menu_executar(1);
}
void r3g_cw_episodio_pronto(const char *id, const char *nome, int t, int e) {
  r3g_ok_addon(id, nome, G5_EPISODE, t, e);
}
int r3g_recomecar_pendente(void) { return v21_recomecar_pendente; }
// O episodio de uma serie Xtream aberta pela pagina de episodios (episodes_mode).
void r3g_ok_xtream_ep(const char *id, int t, int e) {
  r3g_ok_addon(id, e == 1 ? "Piloto" : "Segundo", G5_EPISODE, t, e);
  strcpy(inventory[0].source, "xtream"); strcpy(inventory[0].url, "http://local.invalid/test");
  free(series_catalog); series_catalog = calloc(1, sizeof *series_catalog); parent_series = 0; episodes_mode = 1;
  strcpy(series_catalog->id, id); strcpy(series_catalog->source, "xtream"); strcpy(series_catalog->name, "Serie");
  series_catalog->kind = G5_SERIES;
}
void r3g_limpar_serie(void) { free(series_catalog); series_catalog = NULL; episodes_mode = 0; }
