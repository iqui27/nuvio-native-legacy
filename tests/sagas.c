// A resposta de /movie/<id> vira saga (B1-06): nome limpo, null e lixo.
#include "../src/sagas.c"
#include <assert.h>
int ajustes_tmdb_col(void) { return 1; }
void biblioteca_sagas(const BibSagas *s) { (void)s; }
char *dados_ler(const char *n) { (void)n; return strdup("pt-BR\ntt1\t10\tDuna\ntt2\t0\t\nquebrada\n"); }
static char gravado[256];
int dados_gravar_leve(const char *n, const char *t) { (void)n; snprintf(gravado, sizeof gravado, "%s", t); return 1; }
static const char *chaveTmdb = "x";
const char *desc_chave_tmdb(void) { return chaveTmdb; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
static SDL_atomic_t pedidos;
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)s; (void)c; SDL_AtomicAdd(&pedidos, 1);
  *st = 200;
  if (strstr(u, "/tt3?")) return strdup("{\"belongs_to_collection\":{\"id\":7,\"name\":\"John Wick - Coleção\"}}");
  *st = 500; return NULL;
}
void vertudo_colecao(const ColFolder *f) { assert(f->nSources == 1 && f->sources[0].tmdbId == 7 && !strcmp(f->title, "John Wick")); }
static CatItem item(const char *id, const char *tipo) {
  CatItem c; memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", id); snprintf(c.tipo, sizeof c.tipo, "%s", tipo); return c;
}
int main(void) {
  long id; char n[96];
  assert(sagas_ler("{\"belongs_to_collection\":{\"id\":726871,\"name\":\"Dune Collection\"},\"genres\":[]}", &id, n, sizeof n) == 1);
  assert(id == 726871 && !strcmp(n, "Dune"));
  assert(sagas_ler("{\"belongs_to_collection\": null,\"genres\":[{\"id\":18,\"name\":\"Drama\"}]}", &id, n, sizeof n) == 0 && !id && !n[0]);
  assert(sagas_ler("{}", &id, n, sizeof n) == -1 && sagas_ler(NULL, &id, n, sizeof n) == -1);
  CatItem a = item("tt1", "movie"), b = item("tt2", "movie"), c = item("tt3", "movie"), d = item("tt4", "movie"), s = item("tt5", "series");
  assert(sagas_de(&a, &id, n, sizeof n) == 1 && id == 10 && !strcmp(n, "Duna"));
  // TMDB desligado: a saga em cache nao junta os filmes; religou, junta de novo.
  chaveTmdb = "";
  assert(sagas_de(&a, &id, n, sizeof n) == -1);
  chaveTmdb = "x";
  assert(sagas_de(&a, &id, n, sizeof n) == 1 && id == 10);
  assert(sagas_de(&b, &id, n, sizeof n) == 0);
  assert(sagas_de(&c, &id, n, sizeof n) == -1 && sagas_de(&s, &id, n, sizeof n) == 0);
  unsigned rev = sagas_revisao();
  sagas_pedir(&a); sagas_pedir(&s); sagas_pedir(&c); sagas_pedir(&c); sagas_pedir(&d);
  for (int i = 0; i < 100 && !gravado[0]; i++) SDL_Delay(20);
  assert(sagas_revisao() != rev);
  assert(sagas_de(&c, &id, n, sizeof n) == 1 && id == 7 && !strcmp(n, "John Wick"));
  // A falha nao vira "sem saga" nem vai para o disco, e nao se repete na sessao.
  assert(sagas_de(&d, &id, n, sizeof n) == -1 && strstr(gravado, "tt3\t7\tJohn Wick") && !strstr(gravado, "tt4"));
  sagas_pedir(&d); SDL_Delay(60);
  assert(SDL_AtomicGet(&pedidos) == 2);
  sagas_abrir(7, "John Wick");
  puts("sagas: OK");
  return 0;
}
