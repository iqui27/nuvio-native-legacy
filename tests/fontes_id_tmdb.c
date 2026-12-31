// "Todos os filmes sem fonte" (31/12/2026): item de catalogo com id do TMDB e
// add-on de fontes que so declara "tt" e "kitsu". Rede falsa, sem chave real.
#define NV_TEST_REDE_BAIXAR_ST_OVERLAY
#define main addonslista_fixture_main
#include "addonslista.c"
#undef main
#include <assert.h>
static int pedidosTmdb, tmdbFora, statusTmdbNoAddon;
char *rede_baixar_st(const char *url, int s, const char *const *h, int *st) {
  if (strstr(url, "api.themoviedb.org")) {
    __atomic_add_fetch(&pedidosTmdb, 1, __ATOMIC_SEQ_CST);
    if (tmdbFora) { if (st) *st = 0; return NULL; }
    if (st) *st = 200;
    if (strstr(url, "/movie/693134/external_ids")) return strdup("{\"id\":693134,\"imdb_id\":\"tt15239678\"}");
    if (strstr(url, "/tv/1429/external_ids")) return strdup("{\"id\":1429,\"imdb_id\":\"tt2560140\"}");
    if (strstr(url, "/find/267440")) return strdup("{\"movie_results\":[],\"tv_results\":[{\"id\":1429}]}");
    if (strstr(url, "/movie/55/")) return strdup("<html>portal</html>");
    if (strstr(url, "/movie/56/")) return strdup("{\"id\":56,\"imdb_id\":nu");
    if (strstr(url, "/movie/1/")) return strdup("{\"id\":1,\"imdb_id\":null}");
    if (st) *st = 404;
    return strdup("{}");
  }
  (void)h;
  if (statusTmdbNoAddon && strstr(url, "/stream/") && strstr(url, "693134")) { if (st) *st = statusTmdbNoAddon; return NULL; }
  char *corpo = rede_baixar(url, s);
  if (st) *st = corpo ? 200 : 0;
  return corpo;
}
#include "../src/addons.c"

static int pedir(const char *id, const char *tipo) {
  Stream *out = NULL;
  int n;
  pedidosAnime[0] = 0;
  n = addons_consultar(id, tipo, NULL, 2, NULL, NULL, &out);
  free(out);
  return n;
}
int main(void) {
  char tt[ARM_ALT_TAM];
  const char *k = idtt_chave();
  assert(idtt_externo("tmdb:693134") && idtt_externo("tvdb:267440:1:5") && idtt_externo("tmdb:t1399"));
  assert(!idtt_externo("tt1") && !idtt_externo("kitsu:1") && !idtt_externo("tmdb:") && !idtt_externo("tmdb:abc") && !idtt_externo(NULL));
  assert(idbase_e_global("tmdb:693134") && idbase_e_global("tvdb:1") && !idbase_e_global("tmdb:") && !idbase_e_global("xperience:1") && !idbase_e_global("tt1"));
  assert(idtt_stream("tmdb:693134", "movie", k, tt, sizeof tt) == 1 && !strcmp(tt, "tt15239678"));
  assert(idtt_stream("tmdb:693134", "movie", k, tt, sizeof tt) == 1 && pedidosTmdb == 1);      // lembrado
  assert(idtt_stream("tvdb:267440:1:5", "series", k, tt, sizeof tt) == 1 && !strcmp(tt, "tt2560140:1:5"));
  assert(idtt_stream("tmdb:1429:0:2", "series", k, tt, sizeof tt) == 1 && !strcmp(tt, "tt2560140:0:2"));
  assert(idtt_stream("tmdb:1429", "series", k, tt, sizeof tt) == 0 && !tt[0]);                  // sem episodio
  assert(idtt_stream("tmdb:1429:5", "series", k, tt, sizeof tt) == 0);                          // sem temporada
  assert(idtt_stream("tmdb:1", "movie", k, tt, sizeof tt) == 0 && !tt[0]);                      // null no TMDB
  assert(idtt_stream("tmdb:693134", "tv", k, tt, sizeof tt) == 0);                              // canal
  tmdbFora = 1;
  assert(idtt_stream("tmdb:77", "movie", k, tt, sizeof tt) == -1);
  tmdbFora = 0;
  assert(idtt_stream("tmdb:77", "movie", k, tt, sizeof tt) == 0);                               // falha nao fica
  assert(idtt_stream("tmdb:55", "movie", k, tt, sizeof tt) == -1);                              // HTML nao e "sem IMDb"
  assert(idtt_stream("tmdb:56", "movie", k, tt, sizeof tt) == -1);                              // cortado no meio
  { int antes = pedidosTmdb; assert(idtt_stream("tmdb:55", "movie", k, tt, sizeof tt) == -1 && pedidosTmdb == antes + 1); }
  assert(idtt_stream("tmdb:88", "movie", "", tt, sizeof tt) == -1);

  // Um addon so de tt/kitsu (AIOStreams), um que aceita tmdb: e um que nao diz.
  assert(addons_adicionar("So IMDb", "https://anime.test/manifest.json"));
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\",\"series\"],\"idPrefixes\":[\"tt\",\"kitsu\"]}]}");
  assert(pedir("tmdb:693134", "movie") == 0);
  assert(strstr(pedidosAnime, "movie/tt15239678.json"));      // antes: nenhum pedido
  assert(!strstr(pedidosAnime, "tmdb"));
  assert(pedir("tmdb:1429:1:5", "series") == 3);              // tt + kitsu do mesmo episodio, sem repetir
  assert(strstr(pedidosAnime, "series/tt2560140:1:5"));
  assert(pedir("tmdb:1", "movie") == 0 && !pedidosAnime[0]);  // sem IMDb: ninguem a perguntar
  // Rede do TMDB fora: "nao respondeu", nunca "nao tem este titulo".
  { Stream *out = NULL; Resumo rs = {0};
    tmdbFora = 1;
    assert(consultar("tmdb:99", "movie", NULL, 1, NULL, NULL, &out, &rs, 0, nv_perfil_sessao_ler()) == 0);
    assert(rs.consultados == 1 && rs.semResposta == 1 && rs.responderam == 0);
    assert(addon[0].mudoSeg == 0);                                              // nem foi perguntado
    tmdbFora = 0; free(out); }
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\",\"tmdb:\"]}]}");
  pedir("tmdb:693134", "movie");
  assert(strstr(pedidosAnime, "tmdb") && !strstr(pedidosAnime, "tt15239678"));   // o id dele, uma vez
  // So "tmdb:" (ou "tmdb:" e "tt"): nada a traduzir, nada a esperar do TMDB.
  { int antes = pedidosTmdb; pedir("tmdb:4242", "movie"); assert(pedidosTmdb == antes); }
  addons_manifesto_lido(0, "{\"resources\":[\"stream\"],\"types\":[\"movie\",\"series\"]}");
  pedir("tmdb:693134", "movie");
  assert(strstr(pedidosAnime, "movie/tt15239678.json") && strstr(pedidosAnime, "693134"));   // vazio: tenta o do catalogo
  assert(pedir("tmdb:1429:1:5", "series") == 2 && !strstr(pedidosAnime, "1429"));             // achou: um pedido so
  for (int k2 = 0; k2 < 2; k2++) {                                                             // 404 = nao conhece; 503 = nao se sabe
    Stream *out = NULL; Resumo rs = {0};
    statusTmdbNoAddon = k2 ? 503 : 404;
    assert(consultar("tmdb:693134", "movie", NULL, 1, NULL, NULL, &out, &rs, 0, nv_perfil_sessao_ler()) == 0);
    assert(rs.responderam == !k2 && rs.semResposta == k2);
    free(out);
  }
  statusTmdbNoAddon = 0;
  // Um que aceita tmdb: e kitsu nao estraga o ARM do que so aceita tt e kitsu.
  assert(addons_adicionar("So IMDb 2", "https://anime.test/b/manifest.json"));
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"series\"],\"idPrefixes\":[\"tmdb:\",\"kitsu\"]}]}");
  addons_manifesto_lido(1, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"series\"],\"idPrefixes\":[\"tt\",\"kitsu\"]}]}");
  assert(pedir("tmdb:1429:1:5", "series") == 5);                                              // 2 (kitsu) + 3 (tt + kitsu)
  nAddon = 1;
  addons_manifesto_lido(0, "{\"resources\":[\"stream\"],\"types\":[\"movie\"]}");
  pedir("tt15239678", "movie");
  assert(!strncmp(pedidosAnime, "movie/tt15239678.json", 21));                   // IMDb: como sempre
  puts("fontes_id_tmdb: ok");
  return 0;
}
