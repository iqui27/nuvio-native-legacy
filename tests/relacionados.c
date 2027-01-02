#define NUVIO_TRAILER_TEST
#include "../src/extras.c"
#include <assert.h>

static int pedidos;

void marco(const char *nome) { (void)nome; }
const char *rede_url_log(const char *url, char *dst, unsigned tam) {
  snprintf(dst, tam, "%s", url);
  return dst;
}
int trakt_cabecalhos(const char **cab, char *aut, size_t na, char *chave, size_t nc) {
  (void)aut; (void)na; (void)chave; (void)nc;
  cab[0] = NULL;
  return 1;
}
char *rede_baixar_com_teste(const char *url, int segundos, const char *const *cab) {
  (void)segundos; (void)cab;
  assert(strstr(url, "/shows/tt1234567/related?"));
  pedidos++;
  if (pedidos > 1) return strdup("[]");
  return strdup("[{\"title\":\"A\",\"ids\":{\"imdb\":\"tt1000001\"},"
                "\"images\":{\"poster\":[\"https://media.trakt.tv/a.jpg.webp\"]}},"
                "{\"title\":\"B\",\"ids\":{\"imdb\":\"tt1000002\"},"
                "\"images\":{\"poster\":[]},\"colors\":{\"poster\":[\"#abcdef\"]}},"
                "{\"title\":\"C\",\"ids\":{\"imdb\":\"tt1000003\"},"
                "\"colors\":{\"poster\":[\"#abcdef\"]},\"images\":{\"poster\":[\"media.trakt.tv\\/c.jpg.webp\"]}},"
                "{\"title\":\"Sem IMDb\"},"
                "{\"title\":\"D\",\"ids\":{\"imdb\":\"tt1000004\"}},"
                "{\"title\":\"E\",\"ids\":{\"imdb\":\"tt1000005\"},"
                "\"images\":{\"poster\":[\"ftp://invalid.test/e.jpg\"]}}]");
}

int main(void) {
  strcpy(idPedido, "tt1234567");
  // O TMDB ja publicou a fileira. O Trakt nao deve substitui-la.
  nRel = 1;
  strcpy(rel[0].poster, "https://image.tmdb.org/t/p/w342/a.jpg");
  relacionadosEPublicar(idPedido, 1, 1);
  assert(!pedidos && !strcmp(extras_relacionado_poster(0), "https://image.tmdb.org/t/p/w342/a.jpg"));
  nRel = 0;
  relacionadosEPublicar(idPedido, 1, 1);
  assert(pedidos == 1 && extras_n_relacionados() == 5);
  assert(!strcmp(extras_relacionado_poster(0), "https://media.trakt.tv/a.jpg"));
  assert(!strcmp(extras_relacionado_poster(1), "https://images.metahub.space/poster/medium/tt1000002/img"));
  assert(!strcmp(extras_relacionado_poster(2), "https://media.trakt.tv/c.jpg"));
  assert(!strcmp(extras_relacionado_poster(3), "https://images.metahub.space/poster/medium/tt1000004/img"));
  assert(!strcmp(extras_relacionado_poster(4), "https://images.metahub.space/poster/medium/tt1000005/img"));
  nRel = 0;
  relacionadosEPublicar(idPedido, 1, 1);
  assert(pedidos == 2 && extras_n_relacionados() == 0);
  puts("relacionados: ok");
  return 0;
}
