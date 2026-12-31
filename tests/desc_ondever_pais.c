// O selo "onde assistir" do detalhe usa a oferta do PAIS da pessoa, nao a do
// Brasil. Rede simulada: sem chave real nem conta. O pais sai da regiao do
// idioma do TMDB, que e a reserva de ondever_pais sem a consulta por IP.
//
//   bash tests/desc_ondever_pais.sh
#include "../src/descoberta.c"
#include <assert.h>

static const char *idioma;
const char *ajustes_tmdb_idioma(void) { return idioma; }
int ajustes_tmdb_ligado(void) { return 1; }
int ajustes_tmdb_basico(void) { return 0; }
int ajustes_tmdb_arte(void) { return 0; }
int ajustes_tmdb_elenco(void) { return 0; }
int ajustes_logo_addon(void) { return 0; }
char *rede_baixar(const char *url, int timeout) {
  (void)timeout;
  if (strstr(url, "/find/")) return strdup("{\"movie_results\":[{\"id\":7}]}");
  assert(strstr(url, "/movie/7/watch/providers"));
  return strdup("{\"id\":7,\"results\":{"
    "\"BR\":{\"flatrate\":[{\"provider_name\":\"Netflix\"}],"
           "\"rent\":[{\"provider_name\":\"Aluguel BR\"}]},"
    "\"PT\":{\"flatrate\":[{\"provider_name\":\"Disney Plus\",\"logo_path\":\"/d.png\"}]}}}");
}

static CatItem item(const char *regiao) {
  static CatItem d;
  memset(&d, 0, sizeof d);
  idioma = regiao;
  fotosDoElenco(&d, "tt1", 0, 0);
  return d;
}

int main(void) {
  CatItem d;
  snprintf(tmdbChave, sizeof tmdbChave, "test-only");
  d = item("pt-PT");
  assert(!strcmp(d.provNome, "Disney Plus"));
  assert(!strcmp(d.provLogo, "https://image.tmdb.org/t/p/w92/d.png"));
  assert(!d.alugNome[0]);   // aluguel do BR nao vaza para PT
  d = item("en-CA");        // pais sem oferta: selo vazio
  assert(!d.provNome[0] && !d.alugNome[0] && !d.compNome[0]);
  d = item("pt-BR");        // no Brasil nada muda
  assert(!strcmp(d.provNome, "Netflix") && !strcmp(d.alugNome, "Aluguel BR"));
  puts("desc ondever pais: selo segue o pais");
  return 0;
}
