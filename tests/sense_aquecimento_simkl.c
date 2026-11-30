// Onda 3 Lote B — Simkl activities/ratings parser & rated_at incremental sync.
#include "../src/simkl.c"
#define main simkl_cw_fixture_main
#define atividades fixture_activities
#define rede_pedir rede_pedir_fixture
#include "simkl_cw.c"
#undef rede_pedir
#undef atividades
#undef main

#define FALHA(m) do { fprintf(stderr, "sense_aquecimento_simkl: %s:%d: %s\n", __FILE__, __LINE__, m); return 1; } while (0)
#define CHK(c, m) do { if (!(c)) FALHA(m); } while (0)

enum { SO_EMPATE, INCLUSIVO, EXCLUSIVO };
static int cenario;
static const char *ratingsPrimeira, *ratingsSegunda;
static const char *ratingsVazias = "{\"movies\":[]}";
static char cursorImportado[48];
static int importacaoCompleta, chamadas, nImportadas;
static unsigned char importadas[514];

int rede_pedir(const RedePedido *req, RedeResposta *res) {
  if (!strstr(req->url, "/sync/ratings?")) return rede_pedir_fixture(req, res);
  chamadas++;
  const char *data = strstr(req->url, "date_from=");
  const char *ratings = ratingsPrimeira;
  if (data && cenario == EXCLUSIVO)
    ratings = !strcmp(data, "date_from=2026-02-05T10:00:00Z") ? ratingsSegunda : ratingsVazias;
  res->status = 200;
  res->corpo = strdup(ratings);
  return 1;
}

int farolsinal_importacao_pode(int perfil, FarolNotaOrigem origem,
                               unsigned long long conta, char *cursor, size_t cap,
                               int *completo) {
  assert(perfil == 2 && origem == FSIN_ORIG_SIMKL && conta == 123);
  snprintf(cursor, cap, "%s", cursorImportado);
  *completo = importacaoCompleta;
  return 1;
}

int farolsinal_importar_notas(int perfil, uint64_t sessao,
                              const FarolNotaSync *notas, int n) {
  assert(perfil == 2 && sessao == 1);
  for (int i = 0; i < n; i++) {
    int id = atoi(notas[i].id + 2);
    assert(id >= 1 && id <= 514);
    // O importador real também é idempotente para o mesmo ID e timestamp.
    if (!importadas[id - 1]) nImportadas++;
    importadas[id - 1] = 1;
  }
  return 1;
}

int farolsinal_importacao_marcar(int perfil, uint64_t sessao, FarolNotaOrigem origem,
                                 unsigned long long conta, const char *cursor, int completo) {
  assert(perfil == 2 && sessao == 1 && origem == FSIN_ORIG_SIMKL && conta == 123);
  snprintf(cursorImportado, sizeof cursorImportado, "%s", cursor);
  importacaoCompleta = completo;
  return 1;
}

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
  CHK(loteNotasCursor(lote, datas, n - 1, cursor, sizeof cursor) == 511 &&
      !strcmp(cursor, "2026-02-05T10:08:30Z"),
      "cursor não pula nota empatada que ficou fora do lote");

  tokenAtual = TOKEN;
  SmkPedido pedido = pedidoCapturar();
  BibCarga carga = {.pedido = pedido, .perfil = 2, .cred = credGeracao};
  char ultimaNota[128];
  int falhasCursor = 0;
  for (cenario = SO_EMPATE; cenario <= EXCLUSIVO; cenario++) {
    memset(importadas, 0, sizeof importadas);
    cursorImportado[0] = 0;
    importacaoCompleta = chamadas = nImportadas = 0;
    int total = cenario == SO_EMPATE ? 513 : 514;
    usados = snprintf(jsonLote, sizeof jsonLote, "{\"movies\":[");
    for (int i = 1; i <= total; i++) {
      const char *data = cenario == INCLUSIVO && i == 1 ? "2026-02-05T09:59:59Z"
                       : cenario == EXCLUSIVO && i == 514 ? "2026-02-05T10:00:01Z"
                       : "2026-02-05T10:00:00Z";
      usados += snprintf(jsonLote + usados, sizeof jsonLote - (size_t)usados,
                         "%s{\"rating\":8,\"rated_at\":\"%s\",\"ids\":{\"imdb\":\"tt%07d\"}}",
                         i == 1 ? "" : ",", data, i);
    }
    snprintf(jsonLote + usados, sizeof jsonLote - (size_t)usados, "]}");
    snprintf(ultimaNota, sizeof ultimaNota,
             "{\"movies\":[{\"rating\":8,\"rated_at\":\"2026-02-05T10:00:01Z\","
             "\"ids\":{\"imdb\":\"tt0000514\"}}]}");
    ratingsPrimeira = jsonLote;
    ratingsSegunda = ultimaNota;
    for (int tentativa = 0; tentativa < 3 && !importacaoCompleta; tentativa++)
      simklSincronizarGosto(carga, pedido, 123, NULL, NULL, NULL);
    if (nImportadas != total || !importacaoCompleta) {
      fprintf(stderr, "cenário %d: %d/%d, completo=%d, cursor=%s\n",
              cenario, nImportadas, total, importacaoCompleta, cursorImportado);
      falhasCursor++;
      continue;
    }
    printf("cenário %d: %d/%d, completo=1\n", cenario, nImportadas, total);
    CHK(!strcmp(cursorImportado, cenario == EXCLUSIVO ? "2026-02-05T10:00:01Z" :
                                                       "2026-02-05T10:00:00Z"),
        "cursor final é a data da última nota importada");
    int chamadasAntes = chamadas;
    simklSincronizarGosto(carga, pedido, 123, NULL, NULL, NULL);
    CHK(chamadas == chamadasAntes, "lote completo não repete a consulta");
  }

  if (falhasCursor) return 1;
  printf("sense_aquecimento_simkl: ok\n");
  return 0;
}
