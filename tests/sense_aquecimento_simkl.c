// Onda 3 Lote B — Simkl activities/ratings parser & rated_at incremental sync.
#include "../src/simkl.c"
#define main simkl_cw_fixture_main
#define atividades fixture_activities
#include "simkl_cw.c"
#undef atividades
#undef main

#define FALHA(m) do { fprintf(stderr, "sense_aquecimento_simkl: %s:%d: %s\n", __FILE__, __LINE__, m); return 1; } while (0)
#define CHK(c, m) do { if (!(c)) FALHA(m); } while (0)

int main(void) {
  static const char ativ0[] =
    "{\"all\":\"2026-02-01T00:00:00Z\","
    "\"tv_shows\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-10T00:00:00Z\"},"
    "\"anime\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":null},"
    "\"movies\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-15T00:00:00Z\"}}";
  static const char ativSame[] =
    "{\"all\":\"2026-02-02T00:00:00Z\","
    "\"tv_shows\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-10T00:00:00Z\"},"
    "\"anime\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":null},"
    "\"movies\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-15T00:00:00Z\"}}";
  static const char ativAnimeRated[] =
    "{\"all\":\"2026-02-03T00:00:00Z\","
    "\"tv_shows\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-10T00:00:00Z\"},"
    "\"anime\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-02-03T12:00:00Z\"},"
    "\"movies\":{\"completed\":\"2026-01-01T00:00:00Z\",\"rated_at\":\"2026-01-15T00:00:00Z\"}}";

  CHK(simkl_atividades_notas_mudaram(ativ0, ativSame) == 0, "rated_at igual = 0");
  CHK(simkl_atividades_notas_mudaram(ativ0, ativAnimeRated) == 1, "anime rated_at mudou = 1");
  CHK(simkl_atividades_notas_mudaram(NULL, ativ0) == 1, "inicial = 1");

  FarolNotaSync out[16];
  char maisNova[48] = "";
  static const char ratingsJson[] =
    "{\"movies\":[{\"user_rated_at\":\"2026-02-05T10:00:00Z\",\"user_rating\":9,"
    "\"movie\":{\"title\":\"M\",\"ids\":{\"imdb\":\"tt0133093\",\"tmdb\":603}}}],"
    "\"shows\":[{\"rated_at\":\"2026-02-07T10:00:00Z\",\"rating\":3,"
    "\"show\":{\"title\":\"S\",\"ids\":{\"imdb\":\"tt0903747\",\"tmdb\":1396}}}],"
    "\"anime\":[{\"user_rated_at\":\"2026-02-09T10:00:00Z\",\"user_rating\":0,"
    "\"anime\":{\"title\":\"A\",\"ids\":{\"tmdb\":5555}}}]}";

  int n = simkl_ler_notas(ratingsJson, out, 16, maisNova, sizeof maisNova);
  CHK(n == 3, "ler_notas leu movie+show+anime");
  CHK(!strcmp(out[0].id, "tt0133093") && out[0].nota == 9 && out[0].tipo == DIARIO_FILME &&
      out[0].origem == FSIN_ORIG_SIMKL && out[0].tmdb == 603, "movie ok");
  CHK(!strcmp(out[1].id, "tt0903747") && out[1].nota == 3 && out[1].tipo == DIARIO_SERIE,
      "show nota 3 ok");
  CHK(!strcmp(out[2].id, "tmdb:5555") && out[2].nota == 0 && out[2].tipo == DIARIO_SERIE,
      "anime tmdb + nota 0 remocao ok");
  CHK(!strcmp(maisNova, "2026-02-09T10:00:00Z"), "maisNova mais recente");

  CHK(simkl_ler_notas("{\"movies\":[{\"user_rating\":9", out, 16, maisNova, sizeof maisNova) == -1,
      "JSON truncado rejeitado (-1)");
  CHK(simkl_ler_notas("{}", out, 16, maisNova, sizeof maisNova) == 0, "objeto vazio = 0");

  const char extremos[] = "{\"movies\":["
    "{\"rating\":1e99,\"ids\":{\"imdb\":\"tt1111111\"}},"
    "{\"rating\":10.5,\"ids\":{\"imdb\":\"tt2222222\"}},"
    "{\"rating\":8,\"ids\":{\"tmdb\":1e99}}]}";
  CHK(simkl_ler_notas(extremos, out, 16, maisNova, sizeof maisNova) == 0,
      "notas e IDs fora dos limites são rejeitados antes do cast");

  // Resposta em ordem inversa com a primeira nota omitida empatada com a
  // última nota do lote. O cursor deve parar antes desse empate.
  char jsonLote[65536];
  int usados = snprintf(jsonLote, sizeof jsonLote, "{\"movies\":[");
  for (int i = 512; i >= 0; i--) {
    int segundo = i == 512 ? 511 : i;
    usados += snprintf(jsonLote + usados, sizeof jsonLote - (size_t)usados,
                        "%s{\"rating\":8,\"rated_at\":\"2026-02-05T10:%02d:%02dZ\","
                        "\"ids\":{\"imdb\":\"tt%07d\"}}",
                        i == 512 ? "" : ",", segundo / 60, segundo % 60, i + 1);
  }
  snprintf(jsonLote + usados, sizeof jsonLote - (size_t)usados, "]}");
  static FarolNotaSync lote[SMK_GOSTO_MAX + 1];
  static SimklDataNota datas[SMK_GOSTO_MAX + 1];
  char cursor[48] = "";
  n = lerNotas(jsonLote, lote, SMK_GOSTO_MAX + 1, datas, NULL, 0);
  CHK(n == 513 && !strcmp(lote[0].id, "tt0000001"), "lote pega as notas mais antigas");
  CHK(loteNotasCursor(lote, datas, n, cursor, sizeof cursor) == 512 &&
      !strcmp(cursor, "2026-02-05T10:08:30Z"),
      "cursor não pula nota empatada que ficou fora do lote");

  printf("sense_aquecimento_simkl: ok\n");
  return 0;
}
