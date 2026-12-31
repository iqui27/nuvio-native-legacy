// Actual production subtitle worker; offline providers and measurements only.
#include <time.h>
int teste_clock_gettime(clockid_t c, struct timespec *t);
#define clock_gettime teste_clock_gettime
#include "stub_perfisessao.h"
#include "../src/addons.c"
#undef clock_gettime
#include <assert.h>
// idtt.h (id do TMDB): nenhum titulo daqui precisa de traducao.
char *rede_baixar_st(const char *u, int s, const char *const *h, int *st) {
  (void)u; (void)s; (void)h; if (st) *st = 0; return NULL;
}
char *rede_baixar_bin(const char *url, int segundos, long *n) {
  (void)url; (void)segundos;
  if (n) *n = 0;
  return NULL;
}
static unsigned long long agoraTeste;
static int prazoCenario, tentativasCauda;
static unsigned atrasoInicio;
void prazo_auto_iniciar(void);
void prazo_auto_avancar(unsigned ms);
int prazo_auto_selecionou(void);
int teste_clock_gettime(clockid_t c, struct timespec *t) {
  (void)c; t->tv_sec = (time_t)(agoraTeste / 1000u); t->tv_nsec = (long)(agoraTeste % 1000u) * 1000000L; return 0;
}
static void avancar(unsigned ms) {
  unsigned long long fim = agoraTeste + ms;
  while (agoraTeste < fim) {
    agoraTeste += fim - agoraTeste > 500 ? 500 : fim - agoraTeste;
    if (prazoCenario) prazo_auto_avancar((unsigned)agoraTeste);
  }
}
static const char *responses[3];
static const char *manifests[3];
static int unprobed = -1;
static char ultimaUrl[3][2048];
static int desligaIdx = -1;
static int recusaExtras, semRange, trechos;
static void (*antesDaResposta)(void);
static _Atomic int requests;
static int status[3] = {200, 200, 200};
const char *rede_ultimo_erro(void) { return ""; }
const char *rede_url_publica(const char *url, char *dst, unsigned tam) {
  (void)url; snprintf(dst, tam, "redacted"); return dst;
}
int xtream_url_limitada(const char *url) { (void)url; return 0; }
char *rede_baixar_medido_controle(const char *url, int seconds,
                                  const char *const *headers,
                                  const RedeControle *controle,
                                  RedeMedida *medida) {
  int idx = -1;
  assert(!headers && !controle && seconds == LEG_TETO_S);
  for (int i = 0; i < 3; i++) {
    char base[80]; snprintf(base, sizeof base, "https://fixture.invalid/provider%d/", i);
    if (!strncmp(url, base, strlen(base))) idx = i;
  }
  assert(idx >= 0 && strstr(url, "/subtitles/") && strstr(url, ".json"));
  requests++;
  if (prazoCenario) avancar(15000);
  snprintf(ultimaUrl[idx], sizeof ultimaUrl[idx], "%s", url);
  if (recusaExtras && strstr(url, "videoSize=")) {
    *medida = (RedeMedida){ .status = 400, .bytes = 5, .ms = 7 };
    return strdup("nope!");
  }
  *medida = (RedeMedida){ .status = status[idx], .bytes = responses[idx] ? (long)strlen(responses[idx]) : 0, .ms = 7 };
  char *resposta = responses[idx] ? strdup(responses[idx]) : NULL;
  if (antesDaResposta) antesDaResposta();
  return resposta;
}
// #201: os dois Range do hash. Conteudo deterministico: byte = posicao % 251.
char *rede_baixar_trecho_st(const char *url, int segundos, long long ini, long long fim,
                            long *tam, int *st, int *erro, char *final, unsigned tamFinal) {
  char *b;
  (void)final; (void)tamFinal;
  assert(!strncmp(url, "https://cdn.fixture.invalid/", 28));
  trechos++;
  if (erro) *erro = 0;
  if (prazoCenario && !ini) avancar(atrasoInicio);
  if (prazoCenario && ini > 0) {
    tentativasCauda++; avancar((unsigned)segundos * 1000u);
    if (st) *st = 0;
    if (erro) *erro = 28;
    *tam = 0;
    return NULL;
  }
  if (semRange) { if (st) *st = 200; }
  else if (st) *st = 206;
  b = malloc((size_t)(fim - ini + 2));
  for (long i = ini; i <= fim; i++) b[i - ini] = (char)(i % 251);
  b[fim - ini + 1] = 0;
  *tam = fim - ini + 1;
  return b;
}
const char *i18n(const char *text) { return text; }
static void run(int n, const char *id, const char *tipo) {
  const char *nomes[] = {"OpenSubtitles", "Subs.ro", "Community Subtitles"};
  memset(addon, 0, sizeof addon); nAddon = n;
  for (int i = 0; i < n; i++) {
    addon[i].ativo = addon[i].legenda = 1;
    addon[i].sondado = i != unprobed;
    if (i == desligaIdx) addon[i].ativo = 0;   // desligado na conta
    snprintf(addon[i].base, sizeof addon[i].base, "https://fixture.invalid/provider%d", i);
    snprintf(addon[i].nome, sizeof addon[i].nome, "%s", nomes[i]);
    if (manifests[i]) capacidadesDoManifesto(i, manifests[i]);
  }
  snprintf(legId, sizeof legId, "%s", id); snprintf(legTipo, sizeof legTipo, "%s", tipo);
  legParar = 0; fioLegVivo = 1; buscarLegendas(NULL); assert(!fioLegVivo);
}
static void dense(char *json, size_t size, int provider) {
  const char *langs[] = {"ron", "spa", "eng", "kor"};
  snprintf(json, size, "{\"subtitles\":[");
  for (int l = 0; l < 4; l++) for (int i = 0; i < LEG_MAX + 2; i++) {
    char item[220];
    snprintf(item, sizeof item, "%s{\"lang\":\"%s\",\"url\":\"https://fixture.invalid/PRIVATE_TOKEN/%d-%d-%d.srt\"}",
             (l || i) ? "," : "", langs[l], provider, l, i);
    strncat(json, item, size - strlen(json) - 1);
  }
  strncat(json, "]}", size - strlen(json) - 1);
}
static char *fixture(const char *name) {
  char path[160];
  snprintf(path, sizeof path, "tests/fixtures/subsync/%s.json", name);
  FILE *f = fopen(path, "rb"); assert(f);
  assert(!fseek(f, 0, SEEK_END)); long n = ftell(f); assert(n > 0);
  rewind(f); char *body = calloc((size_t)n + 1, 1); assert(body);
  assert(fread(body, 1, (size_t)n, f) == (size_t)n); fclose(f);
  return body;
}

static int serverFixtureUrl(const char *url) {
  return url && !strcmp(url, "https://server.invalid/PRIVATE_TOKEN");
}
static int serverFixture(const char *url, Legenda *out, int max, char *id, size_t tam) {
  assert(!strcmp(url, "https://server.invalid/PRIVATE_TOKEN") && max >= 1);
  memset(out, 0, sizeof *out);
  strcpy(out->url, "https://server.invalid/subtitle.srt");
  strcpy(out->provedor, "Emby"); out->addonIndice = -11;
  snprintf(id, tam, "tt7654321:2:3");
  return 1;
}
static const char *serverFixtureId = "";
static int serverCalls;
static int serverFixtureLoopbackUrl(const char *url) {
  return url && !strcmp(url, "http://127.0.0.1:8096/emby/Videos/1001/stream?api_key=PRIVATE_TOKEN");
}
static int serverFixtureLoopback(const char *url, Legenda *out, int max, char *id, size_t tam) {
  assert(!strcmp(url, "http://127.0.0.1:8096/emby/Videos/1001/stream?api_key=PRIVATE_TOKEN") && max >= 1);
  serverCalls++;
  memset(out, 0, sizeof *out);
  strcpy(out->url, "http://127.0.0.1:8096/emby/Videos/1001/mediasource_1001/Subtitles/5/Stream.srt");
  strcpy(out->provedor, "Emby"); out->addonIndice = -11;
  snprintf(id, tam, "%s", serverFixtureId ? serverFixtureId : "");
  return 1;
}
static void waitSubWorker(void) {
  assert(fioLegCriado);
  pthread_join(fioLeg, NULL);
  fioLegCriado = 0;
}
int main(void) {
  // Adapted from 2a7858b24: public Subtitle Sync manifest compatibility,
  // with synthetic episode responses and no configured provider requests.
  {
    char *manifest = fixture("manifest");
    responses[0] = "{\"subtitles\":[{\"id\":\"same\",\"lang\":\"eng\",\"url\":\"https://example.invalid/first.srt\",\"season\":1,\"episode\":2}]}";
    responses[1] = "{\"subtitles\":[{\"id\":\"same\",\"lang\":\"eng\",\"url\":\"https://example.invalid/second.srt\",\"season\":1,\"episode\":2}]}";
    responses[2] = "{\"subtitles\":[{\"id\":\"same\",\"lang\":\"eng\",\"url\":\"https://example.invalid/third.srt\",\"season\":1,\"episode\":2}]}";
    ling_local_legenda("*");
    manifests[0] = manifest;
    manifests[1] = "{\"resources\":[{\"name\":\"subtitles\",\"types\":[\"series\"],\"idPrefixes\":[\"tt\",\"kitsu:\"]}]}";
    unprobed = 2; // A pending/failed probe must preserve assumed capability (#552).
    int before = requests;
    run(3, "tt123:1:2", "series");
    assert(requests - before == 3 && nLegs == 3);
    assert(addon[0].sondado && addon[0].legenda && !addon[0].fonte);
    assert(addon[1].sondado && addon[1].legenda && !addon[1].fonte);
    Legenda list[LEG_MAX]; int ready = 0;
    assert(addons_legendas_copiar(list, LEG_MAX, NULL, &ready) == 3 && ready);
    for (int i = 0; i < 3; i++) {
      assert(list[i].addonIndice == i && !strcmp(list[i].id, "same"));
      assert(strstr(ultimaUrl[i], "/subtitles/series/tt123:1:2.json"));
    }
    manifests[0] = NULL;
    before = requests; run(3, "kitsu:41370:2", "series");
    assert(requests - before == 3 && nLegs == 3);
    for (int i = 0; i < 3; i++)
      assert(strstr(ultimaUrl[i], "/subtitles/series/kitsu:41370:2.json"));
    // An explicit manifest exclusion and a disabled add-on remain excluded.
    manifests[1] = "{\"resources\":[\"stream\"]}";
    desligaIdx = 2;
    before = requests; run(3, "tt123:1:2", "series");
    assert(requests - before == 1 && nLegs == 1);
    manifests[1] = NULL; unprobed = desligaIdx = -1;
    free(manifest);
    puts("episode subtitle fixtures: three providers reach player list");
  }
  // Captured Subtitle Sync 2.1.0 responses; download URLs replaced with markers.
  {
    char *body = fixture("movie"), *manifest = fixture("manifest");
    ling_local_legenda("pt-br"); ling_conta_legenda2("");
    responses[0] = body; run(1, "tt0111161", "movie");
    capacidadesDoManifesto(0, manifest);
    assert(addon[0].legenda && !addon[0].fonte);
    assert(nLegs == 3); // Informational SRT must not enter automatic selection.
    assert(!strcmp(legs[0].idioma, "pob"));
    assert(!strcmp(ling_selo(legs[0].idioma), "PT-BR"));
    assert(strstr(legs[0].rotulo, "Not synced"));
    assert(strcmp(legs[0].rotulo, legs[1].rotulo));
    free(body); body = fixture("extras"); responses[0] = body;
    snprintf(legExt.id, sizeof legExt.id, "tt0111161");
    snprintf(legExt.arquivo, sizeof legExt.arquivo, "The.Shawshank.Redemption.1994.1080p.mkv");
    legExt.tamanho = 1000000;
    run(1, "tt0111161", "movie");
    assert(nLegs == 3 && strstr(ultimaUrl[0], "videoSize=1000000&filename="));
    assert(strstr(legs[0].rotulo, "Weak sync"));
    assert(strstr(legs[1].rotulo, "Syncs when picked"));
    assert(!legs[0].arquivo[0]); // A display label is not a release filename.
    memset(&legExt, 0, sizeof legExt);
    free(body); free(manifest);
  }
  {
    int t, e;
    episodioPedido("tt12409194:0:1", &t, &e); assert(t == 0 && e == 1);
    assert(episodioCorreto("{\"season\":0,\"episode\":1}", NULL, t, e));
    assert(!episodioCorreto("{\"season\":1,\"episode\":1}", NULL, t, e));
    episodioPedido("kitsu:41370:5", &t, &e); assert(t == -1 && e == 5);
    assert(episodioCorreto("{\"season\":1,\"episode\":5}", NULL, t, e));
    episodioPedido("kitsu:41370:0:5", &t, &e); assert(t == 0 && e == 5);
  }

  responses[0] = "{\"subtitles\":[{\"lang\":\"ron\",\"url\":\"https://fixture.invalid/ro.srt\"},{\"lang\":\"spa\",\"url\":\"https://fixture.invalid/es.srt\"},{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/en.srt\"},{\"lang\":\"kor\",\"url\":\"https://fixture.invalid/ko.srt\"}]}";
  ling_conta_legenda("ro"); ling_conta_legenda2(""); ling_local_legenda("*"); run(1, "tt123", "movie");
  assert(nLegs == 4 && !strcmp(legs[0].idioma, "ron") && !strcmp(legs[3].idioma, "kor"));
  assert(!strcmp(legs[0].provedor, "OpenSubtitles"));
  ling_local_legenda(""); ling_conta_legenda(""); run(1, "tt123", "movie"); assert(nLegs == 4);
  // 06/11: idiomas fora da preferencia FICAM (a tela agrupa por idioma);
  // preferencia primeiro, os outros depois.
  ling_conta_legenda("ro"); ling_conta_legenda2("es"); run(1, "tt123", "movie");
  assert(nLegs == 4 && !strcmp(legs[0].idioma, "ron") && !strcmp(legs[1].idioma, "spa") &&
         !strcmp(legs[2].idioma, "eng") && !strcmp(legs[3].idioma, "kor"));

  static char primeiro[200000], segundo[200000]; dense(primeiro, sizeof primeiro, 0); dense(segundo, sizeof segundo, 1);
  responses[0] = primeiro; responses[1] = segundo;
  run(1, "tt123", "movie");
  // Teto POR IDIOMA: 12 nos da preferencia (ro, es, en), 6 no coreano.
  int counts[4] = {0}; const char *langs[] = {"ron", "spa", "eng", "kor"};
  for (int i = 0; i < nLegs; i++) for (int l = 0; l < 4; l++) if (!strcmp(legs[i].idioma, langs[l])) counts[l]++;
  assert(nLegs == 42 && counts[0] == 12 && counts[1] == 12 && counts[2] == 12 && counts[3] == 6);

  // First provider has >12 candidates. Both must be requested and contribute,
  // with the per-language caps and real origin attached.
  int antes = requests; run(2, "tt123", "movie"); assert(requests - antes == 2 && nLegs == 42);
  int providers[2] = {0}; memset(counts, 0, sizeof counts);
  for (int i = 0; i < nLegs; i++) {
    int g = i < 36 ? i / 12 : 3;
    assert(!strcmp(legs[i].idioma, langs[g]));
    for (int j = 0; j < 2; j++) if (!strcmp(legs[i].provedor, j ? "Subs.ro" : "OpenSubtitles")) providers[j]++;
    counts[g]++;
  }
  assert(providers[0] == 21 && providers[1] == 21 && counts[0] == 12 && counts[1] == 12 && counts[2] == 12 && counts[3] == 6);
  // Sem preferencia ("Todas"): todo idioma e "da pessoa", 12 em cada.
  ling_local_legenda("*"); antes = requests; run(2, "tt123", "movie");
  assert(requests - antes == 2 && nLegs == 48);
  for (int i = 0; i < nLegs; i++) assert(!strcmp(legs[i].provedor, (i % 2) ? "Subs.ro" : "OpenSubtitles"));

  // Empty, missing array and HTTP404 are distinguishable without blocking the
  // later provider, and malformed entries never become menu options.
  responses[0] = "{\"subtitles\":[]}";
  responses[1] = "{\"subtitles\":[{\"lang\":\"ron\",\"url\":\"https://fixture.invalid/PRIVATE_TOKEN/ro.srt\"},{\"lang\":\"spa\"},{\"url\":\"https://fixture.invalid/no-lang.srt\"}]}";
  antes = requests; run(2, "tt123", "movie");
  assert(requests - antes == 2 && nLegs == 1 && !strcmp(legs[0].provedor, "Subs.ro"));
  // Repro da revisao: error.* pode repetir URL/config e injetar linhas no log.
  responses[0] = "{\"subtitles\":[{\"id\":\"error.upstream\",\"lang\":\"Falha ao acessar https://fixture.invalid/PRIVATE_TOKEN/subtitles/tt123.json?api_key=PRIVATE_TOKEN\\nINJECTED_DIAGNOSTIC\"}]}";
  run(1, "tt123", "movie"); assert(nLegs == 0);
  // Sem lang, o id de erro tambem e entrada nao confiavel.
  responses[0] = "{\"subtitles\":[{\"id\":\"error.https://fixture.invalid/PRIVATE_TOKEN?config=PRIVATE_CONFIG\\nINJECTED_DIAGNOSTIC\"}]}";
  run(1, "tt123", "movie"); assert(nLegs == 0);
  responses[0] = "{\"error\":\"PRIVATE_TOKEN\"}"; run(2, "tt123", "movie"); assert(nLegs == 1);
  responses[0] = NULL; status[0] = 404; run(2, "tt123", "movie"); assert(nLegs == 1);

  responses[0] = "{\"subtitles\":[{\"lang\":\"ron\",\"url\":\"https://fixture.invalid/ok.srt\",\"season\":2,\"episode\":4},{\"lang\":\"ron\",\"url\":\"https://fixture.invalid/wrong.srt\",\"season\":2,\"episode\":3},{\"lang\":\"ron\",\"url\":\"https://fixture.invalid/filename-wrong.srt\",\"subtitleFileName\":\"Show.S02E03.srt\"}]}";
  status[0] = 200; run(1, "tt123:2:4", "series");
  assert(nLegs == 1 && strstr(legs[0].url, "/ok.srt"));
  // #201: extras do Stremio. Hash medido por dois Range, valores codificados,
  // ordem hash/tamanho/nome; addon que recusa extras ganha o pedido antigo.
  {
    unsigned long long tam = 1000000;
    unsigned char *ini = malloc(LEGEXTRAS_BLOCO), *fim = malloc(LEGEXTRAS_BLOCO);
    char hash[17], esperado[1024];
    for (long i = 0; i < LEGEXTRAS_BLOCO; i++) {
      ini[i] = (unsigned char)(i % 251);
      fim[i] = (unsigned char)(((long)tam - LEGEXTRAS_BLOCO + i) % 251);
    }
    assert(legextras_hash(ini, LEGEXTRAS_BLOCO, fim, LEGEXTRAS_BLOCO, tam, hash));
    free(ini); free(fim);
    responses[0] = "{\"subtitles\":[{\"lang\":\"ces\",\"url\":\"https://fixture.invalid/cs.srt\"},{\"lang\":\"Hebrew (Auto-Subs)\",\"url\":\"https://fixture.invalid/he.srt\"}]}";
    status[0] = 200; ling_local_legenda(""); ling_conta_legenda("cs"); ling_conta_legenda2("he");
    memset(&legExt, 0, sizeof legExt);
    snprintf(legExt.id, sizeof legExt.id, "tt123");
    snprintf(legExt.arquivo, sizeof legExt.arquivo, "Movie Name \xc3\xa7\xc3\xa3o [1080p].mkv");
    legExt.tamanho = tam;
    snprintf(legExt.video, sizeof legExt.video, "https://cdn.fixture.invalid/x/v.mkv");
    trechos = 0; run(1, "tt123", "movie");
    snprintf(esperado, sizeof esperado,
             "https://fixture.invalid/provider0/subtitles/movie/tt123/videoHash=%s&videoSize=1000000&filename=Movie%%20Name%%20%%C3%%A7%%C3%%A3o%%20%%5B1080p%%5D.mkv.json", hash);
    assert(trechos == 2 && !strcmp(ultimaUrl[0], esperado));
    // ISO 639-2/T e nome por extenso: os dois entram.
    assert(nLegs == 2 && !strcmp(legs[0].idioma, "ces") && !strcmp(legs[1].idioma, "heb"));
    // Mesma fonte de novo: o hash vem do cache, sem Range.
    trechos = 0; run(1, "tt123", "movie"); assert(trechos == 0 && strstr(ultimaUrl[0], hash));
    // Servidor sem Range (200): sem hash, nunca um hash errado.
    hashMedido[0] = 0; semRange = 1; trechos = 0; run(1, "tt123", "movie");
    assert(!strstr(ultimaUrl[0], "videoHash=") && strstr(ultimaUrl[0], "/tt123/videoSize=1000000&filename="));
    semRange = 0;
    // P2P local: nada de Range; nome pela URL quando o addon nao deu.
    legExt.arquivo[0] = 0; legExt.tamanho = 0;
    snprintf(legExt.video, sizeof legExt.video, "http://127.0.0.1:11470/abc/0/Show.S01E02.mkv");
    trechos = 0; run(1, "tt123", "movie");
    assert(trechos == 0 && strstr(ultimaUrl[0], "/tt123/filename=Show.S01E02.mkv.json"));
    // Addon que recusa o caminho com extras: pedido antigo em seguida.
    legExt.tamanho = tam; snprintf(legExt.video, sizeof legExt.video, "https://cdn.fixture.invalid/x/v.mkv");
    recusaExtras = 1; antes = requests; run(1, "tt123", "movie");
    assert(requests - antes == 2 && !strcmp(ultimaUrl[0], "https://fixture.invalid/provider0/subtitles/movie/tt123.json") && nLegs == 2);
    assert(!legs[0].comExtras && !legs[1].comExtras);
    recusaExtras = 0;
    // Extras de OUTRO titulo nao vazam.
    run(1, "tt999", "movie"); assert(!strcmp(ultimaUrl[0], "https://fixture.invalid/provider0/subtitles/movie/tt999.json"));
    // Refazer com extras: a mesma resposta nao duplica as entradas.
    legManter = 1; run(1, "tt123", "movie"); assert(nLegs == 2 && !legManter);
    assert(legs[0].comExtras && legs[1].comExtras);
    // Link de legenda maior que o campo: descartado, nunca cortado.
    { static char longo[3000]; char *q = longo;
      q += sprintf(q, "{\"subtitles\":[{\"lang\":\"ces\",\"url\":\"https://fixture.invalid/");
      for (int i = 0; i < 1500; i++) *q++ = 'a';
      sprintf(q, ".srt\"},{\"lang\":\"ces\",\"url\":\"https://fixture.invalid/curto.srt\"}]}");
      responses[0] = longo; memset(&legExt, 0, sizeof legExt); run(1, "tt123", "movie");
      assert(nLegs == 1 && strstr(legs[0].url, "curto.srt")); }
  }

  // Desligado na conta: nenhuma requisicao de legenda ao addon (2.0.3).
  { responses[0] = responses[1] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/x.srt\"}]}";
    memset(ultimaUrl, 0, sizeof ultimaUrl);
    desligaIdx = 1; antes = requests; run(2, "tt123", "movie"); desligaIdx = -1;
    assert(requests - antes == 1 && ultimaUrl[0][0] && !ultimaUrl[1][0]); }

  // Hash + retry nao podem passar do prazo de 30 s da legenda automatica.
  { unsigned long long tam = 1000000;
    responses[0] = "{\"subtitles\":[{\"lang\":\"por\",\"url\":\"https://fixture.invalid/pt.srt\"}]}";
    status[0] = 200; ling_local_legenda("pt"); ling_conta_legenda(""); ling_conta_legenda2("");
    memset(&legExt, 0, sizeof legExt); hashMedido[0] = 0;
    snprintf(legExt.id, sizeof legExt.id, "tt123"); legExt.tamanho = tam;
    snprintf(legExt.video, sizeof legExt.video, "https://cdn.fixture.invalid/x/v.mkv");
    for (atrasoInicio = 0; atrasoInicio <= 6000; atrasoInicio += 6000) {
      agoraTeste = 0; tentativasCauda = 0; nLegs = 0;
      prazoCenario = 1; fioLegVivo = 1; prazo_auto_iniciar();
      avancar(1000); run(1, "tt123", "movie"); avancar(500); prazoCenario = 0;
      assert(prazo_auto_selecionou());
      assert(agoraTeste <= 28500 && tentativasCauda == (atrasoInicio ? 1 : 2));
      assert(!strstr(ultimaUrl[0], "videoHash="));
    } }
  // #606: first nonempty filename field wins, then the URL path basename.
  {
    const char *fields[] = {"subtitleFileName", "movieReleaseName", "filename",
                            "fileName", "name", "title", "release"};
    char json[2048], expected[96];
    memset(&legExt, 0, sizeof legExt);
    status[0] = 200;
    ling_local_legenda("*"); ling_conta_legenda(""); ling_conta_legenda2("");
    for (int first = 0; first <= 7; first++) {
      int used = snprintf(json, sizeof json,
        "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/urlbasename.srt?token=PRIVATE_TOKEN/path#fragment\",\"label\":\"Sync status\"");
      for (int k = 0; k < 7; k++)
        used += snprintf(json + used, sizeof json - used, ",\"%s\":\"%s%s\"",
                         fields[k], k < first ? "" : fields[k], k < first ? "" : ".srt");
      snprintf(json + used, sizeof json - used, "}]}");
      snprintf(expected, sizeof expected, "%s.srt", first < 7 ? fields[first] : "urlbasename");
      responses[0] = json; run(1, "tt606", "movie");
      assert(nLegs == 1 && !strcmp(legs[0].arquivo, expected));
      assert(!strcmp(legs[0].rotulo, "Sync status"));
    }
    // No path or an empty final segment must not become a hostname or query.
    const char *urls[] = {"https://fixture.invalid", "https://fixture.invalid/?token=PRIVATE_TOKEN/path"};
    for (int k = 0; k < 2; k++) {
      snprintf(json, sizeof json, "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"%s\"}]}", urls[k]);
      responses[0] = json; run(1, "tt606", "movie");
      assert(nLegs == 1 && !legs[0].arquivo[0]);
    }
  }

  // #735: selected server item's identity replaces the old stream target.
  {
    memset(&legExt, 0, sizeof legExt);
    strcpy(legExt.id, "em:12345678.1001");
    strcpy(legExt.video, "https://server.invalid/PRIVATE_TOKEN");
    strcpy(legExt.arquivo, "Old.Release.mkv"); legExt.tamanho = 1000000;
    addons_legendas_servidor(serverFixture, serverFixtureUrl);
    responses[0] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/current.srt\",\"season\":2,\"episode\":3}]}";
    int before = requests, ranges = trechos;
    nLegs = 1; strcpy(legs[0].id, "stale");
    run(1, "em:12345678.1001", "series");
    assert(requests == before + 1 && trechos == ranges && nLegs == 2);
    assert(strstr(ultimaUrl[0], "/subtitles/series/tt7654321:2:3.json"));
    assert(!strstr(ultimaUrl[0], "filename=") && !strcmp(legs[0].provedor, "Emby"));
    uint64_t versao = addons_legendas_versao();
    run(0, "em:12345678.1001", "series"); assert(nLegs == 1);
    assert(addons_legendas_versao() != versao);
    versao = addons_legendas_versao();
    run(0, "em:12345678.1001", "series"); assert(nLegs == 1);
    assert(addons_legendas_versao() == versao);
    addons_legendas_servidor(NULL, NULL);
    run(1, "em:12345678.2002", "movie"); assert(nLegs == 1 || nLegs == 0);
    // Public entry clears an old title even when no addon is installed.
    fioLegVivo = 1; nAddon = 0; nLegs = 1;
    versao = addons_legendas_versao();
    addons_buscar_legendas("em:12345678.2003", "movie");
    assert(nLegs == 0 && !strcmp(legId, "em:12345678.2003")); fioLegVivo = 0;
    assert(addons_legendas_versao() != versao);

    // #1001 regression 1: normal remote third-party stream with exigeCabecalhos=1
    // and empty file/size/hash must NOT trigger personal-server handling and MUST
    // preserve the pre-fetched subtitle list (manter = 1).
    memset(&legExt, 0, sizeof legExt);
    responses[0] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/movie.srt\"}]}";
    run(1, "tt0002002", "movie");
    assert(nLegs == 1 && !strcmp(legs[0].provedor, "OpenSubtitles"));
    addons_legendas_servidor(serverFixtureLoopback, serverFixtureLoopbackUrl);
    serverFixtureId = "";
    responses[0] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/extra.srt\"}]}";
    before = requests; int beforeSrv = serverCalls; ranges = trechos;
    addons_legendas_fonte("tt0002002", "movie", "", 0, "",
                          "https://cdn.thirdparty.invalid/media/Release.2024.mkv", 1);
    waitSubWorker();
    assert(serverCalls == beforeSrv && trechos == ranges && requests == before + 1);
    assert(nLegs == 2 && !strcmp(legs[1].url, "https://fixture.invalid/movie.srt"));
    assert(!strcmp(legs[0].provedor, "OpenSubtitles") && !strcmp(legs[0].url, "https://fixture.invalid/extra.srt"));

    responses[0] = "{\"subtitles\":[]}";
    before = requests; beforeSrv = serverCalls;
    addons_legendas_fonte("tt0002002", "movie", "", 0, "",
                          "https://plex.thirdparty.invalid/library/parts/1/file.mkv", 1);
    waitSubWorker();
    assert(serverCalls == beforeSrv && requests == before + 1);
    assert(nLegs == 2 && !strcmp(legs[1].url, "https://fixture.invalid/movie.srt"));

    // #1001 regression 2: third-party / Plex loopback URL with exigeCabecalhos=1
    // is blocked before legServidor(), keeps pre-fetched subtitles, and never
    // leaks filename= via legextras_nome_da_url().
    ultimaUrl[0][0] = 0;
    before = requests; beforeSrv = serverCalls; versao = addons_legendas_versao();
    addons_legendas_fonte("tt0002002", "movie", "", 0, "",
                          "http://127.0.0.1:11470/private/Secret.Leak.mkv", 1);
    assert(!fioLegCriado && serverCalls == beforeSrv && requests == before);
    assert(!ultimaUrl[0][0] && !strstr(legExt.video, "11470"));
    assert(addons_legendas_versao() == versao && nLegs == 2);
    assert(!strcmp(legs[1].url, "https://fixture.invalid/movie.srt"));

    addons_legendas_fonte("tt0002002", "movie", "", 0, "",
                          "http://127.0.0.1:32400/library/parts/1/Private.Plex.mkv", 1);
    assert(!fioLegCriado && serverCalls == beforeSrv && requests == before);
    assert(!ultimaUrl[0][0] && !strstr(legExt.video, "32400"));
    assert(addons_legendas_versao() == versao && nLegs == 2);

    // #1001 regression 3: active personal-server loopback session (confirmed by
    // session predicate) clears pre-fetched subtitles, reaches legServidor(),
    // preserves canonical id when ProviderIds are missing, blocks opaque ids,
    // and survives language restarts.
    responses[0] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/fresh.srt\"}]}";
    before = requests; beforeSrv = serverCalls;
    addons_legendas_fonte("tt0002002", "movie", "", 0, "",
                          "http://127.0.0.1:8096/emby/Videos/1001/stream?api_key=PRIVATE_TOKEN", 1);
    waitSubWorker();
    assert(serverCalls == beforeSrv + 1 && requests == before + 1 && nLegs == 2);
    assert(!strcmp(legs[0].provedor, "Emby") && !strcmp(legs[1].provedor, "OpenSubtitles"));
    assert(!strcmp(legs[1].url, "https://fixture.invalid/fresh.srt"));
    assert(strstr(ultimaUrl[0], "/subtitles/movie/tt0002002.json") && !strstr(ultimaUrl[0], "filename="));

    before = requests;
    addons_legendas_fonte("em:12345678.1001", "movie", "", 0, "",
                          "http://127.0.0.1:8096/emby/Videos/1001/stream?api_key=PRIVATE_TOKEN", 1);
    waitSubWorker();
    assert(requests == before && nLegs == 1 && !strcmp(legs[0].provedor, "Emby"));

    serverFixtureId = "tt7654321:2:3";
    responses[0] = "{\"subtitles\":[{\"lang\":\"eng\",\"url\":\"https://fixture.invalid/current.srt\",\"season\":2,\"episode\":3}]}";
    addons_legendas_fonte("em:12345678.1001", "series", "", 0, "",
                          "http://127.0.0.1:8096/emby/Videos/1001/stream?api_key=PRIVATE_TOKEN", 1);
    waitSubWorker();
    assert(nLegs == 2 && !strcmp(legs[0].provedor, "Emby"));
    before = requests; beforeSrv = serverCalls;
    addons_legendas_reiniciar();
    waitSubWorker();
    assert(serverCalls == beforeSrv + 1 && requests == before + 1 && nLegs == 2);
    assert(!strcmp(legs[0].provedor, "Emby") && strstr(ultimaUrl[0], "/subtitles/series/tt7654321:2:3.json"));

    addons_legendas_servidor(NULL, NULL);
    memset(&legExt, 0, sizeof legExt);
  }
  puts("addon subtitles: provider fairness, real origin, ordered languages, empty/missing/HTTP and episode checks ok");
  return 0;
}
