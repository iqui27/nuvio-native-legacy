// Real protocol parsers plus the real grid worker; no server or renderer.
#include "../src/descoberta.c"
#include "jellyfin.h"
#include "plex.h"
#include <assert.h>

static int phase, calls, proxOffset, falhaUmaVez;
int servidores_pagina(const char *key, int start, int limit, CatItem *out, int max, int *total, int *raw) {
  (void)key;
  assert(start == proxOffset && max == limit && limit <= 60);
  calls++;
  if (falhaUmaVez) { falhaUmaVez = 0; return -1; }
  *total = phase == 3 ? 121 : 2025;
  int restantes = *total - start;
  *raw = restantes < limit ? restantes : limit;
  if (phase == 4 && start == 0) *raw = 55;
  if (phase == 4) assert(*raw <= VT_MAX - (start % VT_MAX));
  proxOffset += *raw;
  int n = *raw < 2 ? *raw : *raw - 1;   // o parser descarta o último registro do lote
  for (int i = 0; i < n; i++) snprintf(out[i].imdb, sizeof out[i].imdb, "em:01234567.%d", start + i + 1);
  return n;
}
int ajustes_busca_cinemeta(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_idioma_ingles(void) { return 0; }
int ajustes_ocultar_nao_lancados(void) { return 0; }
int ajustes_ocultar_filmes_vistos(void) { return 0; }
unsigned cat_revisao_itens(void) { return 0; }
int cat_visto(const CatItem *item) { (void)item; return 0; }
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *out) {
  (void)id; (void)tipo; (void)out; return 0;
}
int extras_mdblist_chave(char *dst, unsigned n) { (void)dst; (void)n; return 0; }
int ajustes_tmdb_ligado(void) { return 0; }
const char *ajustes_tmdb_idioma(void) { return "en-US"; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int m, const char *s) { (void)m; return s; }
const char *nuvem_trakt_cliente(void) { return ""; }
char *rede_baixar(const char *u, int t) { (void)u; (void)t; return NULL; }
char *rede_baixar_com(const char *u, int t, const char *const *h) { (void)h; return rede_baixar(u,t); }
char *rede_baixar_st(const char *u, int t, const char *const *h, int *status) {
  (void)status; return rede_baixar_com(u, t, h);
}
int addons_base_desligada(const char *base) { (void)base; return 0; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }

int main(int argc, char **argv) {
  (void)argc;
  phase = atoi(argv[1]);
  CatItem *item = calloc(2, sizeof *item);
  int total;
  if (phase < 2) {
    JfConta c = {0};
    c.tipo = phase ? JF_TIPO_EMBY : JF_TIPO_JELLYFIN;
    strcpy(c.servidorId, "0123456789abcdef");
    const char *json = "{\"TotalRecordCount\":1,\"Items\":[{\"Id\":\"eeee\",\"Type\":\"Episode\",\"SeriesId\":\"abcd\",\"SeriesName\":\"Show\",\"Name\":\"Pilot\",\"ParentIndexNumber\":1,\"IndexNumber\":2,\"ProviderIds\":{\"Imdb\":\"tt999\"}}]}";
    assert(jf_ler_itens(&c, json, strlen(json), item, 2, &total) == 1);
    assert(!strcmp(item->imdb, phase ? "em:01234567.abcd" : "jf:01234567.abcd"));
  } else if (phase == 2) {
    PxConta c = {0}; strcpy(c.servidorId, "0123456789abcdef");
    const char *json = "{\"MediaContainer\":{\"totalSize\":1,\"Metadata\":[{\"ratingKey\":\"99\",\"type\":\"episode\",\"grandparentRatingKey\":\"42\",\"grandparentTitle\":\"Show\",\"title\":\"Pilot\",\"parentIndex\":1,\"index\":2,\"Guid\":[{\"id\":\"imdb://tt999\"}]}]}}";
    assert(px_ler_itens(&c, json, strlen(json), item, 2, &total) == 1);
    assert(!strcmp(item->imdb, "px:01234567.42"));
  } else if (phase == 3) {
    strcpy(vtBase, "servidores");
    for (int i = 0; i < 3; i++) {
      fioVerTudo(NULL);
      assert(vtPagina == (i < 2 ? (i + 1) * 60 : 121));
      assert(vtFim == (i == 2));
    }
    assert(vtN == 119 && calls == 3);
    free(item); return 0;
  } else {
    strcpy(vtBase, "servidores");
    for (int page = 0; page < 3; page++) {
      vtPagina = vtPaginaInicial = page * VT_MAX;
      vt_store_free(&vtAddon);   // como desc_vertudo_abrir
      vtN = vtFim = 0; vtGeracao++;
      if (page == 1) {
        falhaUmaVez = 1;
        fioVerTudo(NULL);
        assert(vtErro && vtPagina == VT_MAX && vtN == 0);
      }
      for (int i = 0; i < 20 && !vtFim; i++) fioVerTudo(NULL);
      assert(vtFim && !vtErro && vtN > 0 && vtN <= VT_MAX);
      assert(desc_vertudo_servidor_total() == 2025);
      assert(vtPagina == (page < 2 ? (page + 1) * VT_MAX : 2025));
      char primeiro[32];
      snprintf(primeiro, sizeof primeiro, "em:01234567.%d", vtPaginaInicial + 1);
      assert(desc_vertudo_item(0, item) && !strcmp(item->imdb, primeiro));
    }
    assert(vtN == 24 && desc_vertudo_item(23, item) && !strcmp(item->imdb, "em:01234567.2024"));
    free(item); return 0;
  }
  assert(total == 1 && !strcmp(item->tipo, "series"));
  assert(!strcmp(item->titulo, "Show") && !strcmp(item->nomeEpisodio, "Pilot"));
  assert(item->temporada == 1 && item->episodio == 2);
  free(item);
  return 0;
}
