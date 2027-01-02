#include "../src/extras.h"
#include <stdio.h>
#include <string.h>

static int check(const char *nome, int ok) {
  if (!ok) { fprintf(stderr, "FALHOU: %s\n", nome); return 1; }
  printf("ok %s\n", nome);
  return 0;
}

int main(void) {
  const char *json =
    "{\"results\":["
      "{\"site\":\"Vimeo\",\"type\":\"Trailer\",\"key\":\"bad-vimeo\"},"
      "{\"site\":\"YouTube\",\"type\":\"Behind the Scenes\",\"key\":\"badtype\"},"
      "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"AbC_123-xYz\"},"
      "{\"site\":\"YouTube\",\"type\":\"Teaser\",\"key\":\"bad/key\"},"
      "{\"site\":\"YouTube\",\"type\":\"Teaser\",\"key\":\"SecondValid\"}"
    "]}";
  char id[32] = "stale";
  int rc = 0;
  rc |= check("parser filtra site e tipo e preserva ordem", 
              extras_hero_trailer_parse(json, id, sizeof id) == 2 &&
              !strcmp(id, "AbC_123-xYz"));
  strcpy(id, "stale");
  rc |= check("parser rejeita resposta sem video elegivel",
              extras_hero_trailer_parse("{\"results\":[{\"site\":\"Vimeo\",\"type\":\"Trailer\",\"key\":\"abc123\"}]}",
                                        id, sizeof id) == 0 && !id[0]);
  rc |= check("parser tolera corpo ausente", extras_hero_trailer_parse(NULL, id, sizeof id) == 0 && !id[0]);

  { char cert[12];
    const char *serieBr =
      "{\"content_ratings\":{\"results\":["
        "{\"iso_3166_1\":\"US\",\"rating\":\"TV-MA\"},"
        "{\"iso_3166_1\":\"BR\",\"rating\":\"16\"}"
      "]}}";
    const char *serieUs =
      "{\"content_ratings\":{\"results\":["
        "{\"iso_3166_1\":\"BR\",\"rating\":\"\"},"
        "{\"iso_3166_1\":\"US\",\"rating\":\"TV-14\"}"
      "]}}";
    const char *filme =
      "{\"videos\":{\"results\":[{\"iso_3166_1\":\"BR\",\"certification\":\"errado\"}]},"
       "\"release_dates\":{\"results\":["
        "{\"iso_3166_1\":\"BR\",\"release_dates\":[{\"certification\":\"\"}]},"
        "{\"iso_3166_1\":\"US\",\"release_dates\":[{\"certification\":\"R\"}]}"
      "]}}";
    extras_teste_certificacao_tmdb(serieBr, 1, cert, sizeof cert);
    rc |= check("content_ratings de serie prefere BR", !strcmp(cert, "16"));
    extras_teste_certificacao_tmdb(serieUs, 1, cert, sizeof cert);
    rc |= check("content_ratings ignora vazio e cai para US", !strcmp(cert, "TV-14"));
    extras_teste_certificacao_tmdb(filme, 0, cert, sizeof cert);
    rc |= check("release_dates de filme fica no proprio bloco", !strcmp(cert, "R"));
    extras_teste_certificacao_tmdb("{}", 1, cert, sizeof cert);
    rc |= check("classificacao ausente permanece vazia", !cert[0]);

    { char url[512];
      extras_teste_url_ficha(url, sizeof url, 1, 1399, "pt-BR", 0);
      rc |= check("ficha de serie pede content_ratings", strstr(url, "content_ratings") != NULL);
      extras_teste_url_ficha(url, sizeof url, 0, 603, "pt-BR", 0);
      rc |= check("ficha de filme pede release_dates", strstr(url, "release_dates") != NULL);
    }
  }
  puts(rc ? "extras-hero: FALHOU" : "extras-hero: tudo ok");
  return rc ? 1 : 0;
}
