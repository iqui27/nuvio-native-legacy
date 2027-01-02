// Plex: pure parsers on fixture strings, the PIN state machine, the id/GUID
// matching, and the whole integration against tests/plex_server.py (a fake
// plex.tv + PMS). No real server, no real account, never prints a token.
#include "plex.h"
#include "servidores.h"
#include "srvidx.h"
#include "perfis.h"
static uint64_t sessaoTeste = 5, baseTeste = 5;
uint64_t perfis_sessao_geracao(void) { return sessaoTeste; }
int perfis_sessao_atual(uint64_t g) { return g == sessaoTeste; }
int perfis_sessao_travar(uint64_t g) { return perfis_sessao_atual(g); }
int perfis_sessao_tentar(uint64_t g) { return perfis_sessao_travar(g); }
void perfis_sessao_destravar(void) {}
int perfis_fonte_atual(uint64_t g) { return g >= baseTeste && g <= sessaoTeste; }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
uint64_t perfis_fonte_base(void) { return baseTeste; }
#include "idbase.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

// ---- stubs for the app modules plex.c / jellyfin.c talk to
static char dirDados[512];
static int perfilAtivo = 1;
int perfis_ativo(void) { return perfilAtivo; }
int ajustes_jellyfin_ligado(void) { return 1; }
char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  snprintf(dst, tam, "%s/%s", dirDados, nome);
  return dst;
}
char *dados_ler(const char *nome) {
  char c[700];
  FILE *f;
  long n;
  char *b;
  dados_caminho(c, sizeof c, nome);
  f = fopen(c, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1);
  n = (long)fread(b, 1, (size_t)n, f);
  fclose(f);
  b[n] = 0;
  return b;
}
int dados_apagar(const char *nome) { char c[700]; dados_caminho(c, sizeof c, nome); return remove(c) == 0; }
int dados_gravar_leve(const char *nome, const char *conteudo) {
  char c[700];
  FILE *f;
  dados_caminho(c, sizeof c, nome);
  f = fopen(c, "wb");
  if (!f) return 0;
  fputs(conteudo, f);
  return fclose(f) == 0;
}
void dados_fs_travar(void) {}
void dados_fs_liberar(void) {}
// The index feeds the catalogue watched history (issue #617): record it.
static int partialShowHistoryCalls;
static int nHistVistos, nHistDesmarcados;
static char histId[8][16], unmarkId[8][16];
static long long histMs[8];
void cat_historico_definir_tempo(const char *imdb, const char *tipo,
                                 int visto, long long ms) {
  (void)tipo;
  if (imdb && !strcmp(imdb, "tt0000201")) partialShowHistoryCalls++;
  if (!visto) {
    if (nHistDesmarcados < 8)
      snprintf(unmarkId[nHistDesmarcados++], sizeof unmarkId[0], "%s", imdb ? imdb : "");
    return;
  }
  if (nHistVistos >= 8) return;
  snprintf(histId[nHistVistos], sizeof histId[0], "%s", imdb ? imdb : "");
  histMs[nHistVistos] = ms;
  nHistVistos++;
}

#define MACHINE "0123456789abcdef0123456789abcdef01234567"
static char raiz[256];

static unsigned long long ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (unsigned long long)t.tv_sec * 1000ull + (unsigned long long)t.tv_nsec / 1000000ull;
}
static void dormir(unsigned m) { struct timespec d = { m / 1000, (long)(m % 1000) * 1000000L }; nanosleep(&d, NULL); }

static char *controle(const char *rota) {
  char url[400];
  RedePedido p;
  RedeResposta r;
  char *c;
  snprintf(url, sizeof url, "%s/control/%s", raiz, rota);
  memset(&p, 0, sizeof p);
  p.url = url;
  rede_pedir(&p, &r);
  assert(r.erro == REDE_OK && r.status == 200);
  c = strdup(r.corpo ? r.corpo : "");
  rede_resposta_limpar(&r);
  return c;
}
static int conta(const char *h, const char *agulha) {
  int n = 0;
  for (; (h = strstr(h, agulha)) != NULL; h += strlen(agulha)) n++;
  return n;
}
// One counter of /control/counts ("sections", "resources", "ondeck"...).
static int contagem(const char *chave) {
  char agulha[40], *c = controle("counts"), *p;
  int v;
  snprintf(agulha, sizeof agulha, "\"%s\": ", chave);
  p = strstr(c, agulha);
  v = p ? atoi(p + strlen(agulha)) : -1;
  free(c);
  return v;
}
static void apagarConta(PxConta *c) { memset(c, 0, sizeof *c); }
static PxEstado esperarEstado(PxEstado alvo, unsigned prazo) {
  unsigned long long fim = ms() + prazo;
  PxEstado e;
  char d[160];
  while ((e = plex_estado(d, sizeof d)) != alvo && ms() < fim) dormir(20);
  return e;
}

static PxConta contaFixture(void) {
  PxConta c;
  memset(&c, 0, sizeof c);
  snprintf(c.base, sizeof c.base, "http://plex.example:32400");
  snprintf(c.servidorId, sizeof c.servidorId, "%s", MACHINE);
  snprintf(c.token, sizeof c.token, "tok-fixture");
  snprintf(c.dispositivoId, sizeof c.dispositivoId, "nuvio-test-p1");
  return c;
}

// ------------------------------------------------------------- PIN machine
static void testarPin(void) {
  PxPin p;
  unsigned long long t = 1000000;
  pxpin_iniciar(&p);
  assert(p.est == PXP_OCIOSO && !pxpin_vencido(&p, t));
  assert(!pxpin_criado(&p, t, "", "ABCD", 900) && p.est == PXP_OCIOSO);   // no id: refused
  assert(!pxpin_criado(&p, t, "77", "", 900) && p.est == PXP_OCIOSO);     // no code: refused
  assert(pxpin_criado(&p, t, "123456", "WXYZ", 900));
  assert(p.est == PXP_ESPERANDO && !strcmp(p.codigo, "WXYZ"));
  // Not due until the interval has passed.
  assert(!pxpin_vencido(&p, t + PXPIN_INTERVALO_MS - 1) && pxpin_vencido(&p, t + PXPIN_INTERVALO_MS));
  t += PXPIN_INTERVALO_MS;
  pxpin_resultado(&p, t, 0, NULL);                      // pending
  assert(p.est == PXP_ESPERANDO && !pxpin_vencido(&p, t) && pxpin_vencido(&p, t + PXPIN_INTERVALO_MS));
  // Transport failures are tolerated up to the limit, and a good answer resets the count.
  t += PXPIN_INTERVALO_MS;
  pxpin_resultado(&p, t, PX_ERR_REDE, NULL);
  pxpin_resultado(&p, t, PX_ERR_HTTP, NULL);
  pxpin_resultado(&p, t, PX_ERR_REDE, NULL);
  assert(p.est == PXP_ESPERANDO && p.falhas == 3);
  pxpin_resultado(&p, t, 0, NULL);
  assert(p.falhas == 0);
  for (int i = 0; i < PXPIN_FALHAS_MAX; i++) pxpin_resultado(&p, t, PX_ERR_REDE, NULL);
  assert(p.est == PXP_ERRO);
  pxpin_resultado(&p, t, 1, "late-token");              // a finished pin is never revived
  assert(p.est == PXP_ERRO && !p.token[0]);

  // Linked: the token is kept, polling stops being due.
  pxpin_criado(&p, t, "9", "ABCD", 900);
  pxpin_resultado(&p, t + 2000, 1, "acct-token");
  assert(p.est == PXP_LIGADO && !strcmp(p.token, "acct-token") && !pxpin_vencido(&p, t + 99999));
  pxpin_cancelar(&p);                                    // cancel after link keeps the token
  assert(p.est == PXP_LIGADO && p.token[0]);
  // "linked" with an empty token is not a link.
  pxpin_criado(&p, t, "9", "ABCD", 900);
  pxpin_resultado(&p, t, 1, "");
  assert(p.est == PXP_ESPERANDO);

  // plex.tv forgot the pin (404).
  pxpin_resultado(&p, t, PX_ERR_EXPIRADO, NULL);
  assert(p.est == PXP_EXPIRADO);

  // The clock alone expires a waiting pin; the default lifetime is 15 minutes.
  pxpin_criado(&p, t, "9", "ABCD", 0);
  pxpin_relogio(&p, t + 899 * 1000);
  assert(p.est == PXP_ESPERANDO);
  pxpin_relogio(&p, t + 900 * 1000);
  assert(p.est == PXP_EXPIRADO);
  pxpin_criado(&p, t, "9", "ABCD", 60);
  pxpin_resultado(&p, t + 61 * 1000, 0, NULL);          // an answer after the deadline still expires it
  assert(p.est == PXP_EXPIRADO);

  // Cancel wipes any token and ends polling.
  pxpin_criado(&p, t, "9", "ABCD", 900);
  pxpin_cancelar(&p);
  assert(p.est == PXP_CANCELADO && !pxpin_vencido(&p, t + 99999));
  pxpin_resultado(&p, t, 1, "x");
  assert(p.est == PXP_CANCELADO && !p.token[0]);
  printf("pin state machine ok\n");
}

// ------------------------------------------------------------------ parsers
static const char PIN_NOVO[] =
  "{\"id\":123456,\"code\":\"WXYZ\",\"product\":\"Nuvio\",\"trusted\":false,\"expiresIn\":900,"
  "\"createdAt\":\"2026-10-04T10:00:00Z\",\"authToken\":null,\"newRegistration\":null}";
static const char PIN_LIGADO[] =
  "{\"id\":123456,\"code\":\"WXYZ\",\"expiresIn\":412,\"authToken\":\"plexacct-from-fixture\"}";

static const char RECURSOS[] =
  "[{\"name\":\"Phone\",\"product\":\"Plex for Android\",\"provides\":\"player\",\"clientIdentifier\":\"aaaa\"},"
  " {\"name\":\"Shared Box\",\"product\":\"Plex Media Server\",\"provides\":\"server\","
  "  \"clientIdentifier\":\"ABCDEF0123456789ABCDEF0123456789ABCDEF01\",\"productVersion\":\"1.40.1\","
  "  \"owned\":false,\"accessToken\":\"shared-srv-token\",\"connections\":["
  "   {\"protocol\":\"https\",\"address\":\"203.0.113.9\",\"port\":32400,"
  "    \"uri\":\"https://203-0-113-9.hash.plex.direct:32400\",\"local\":false,\"relay\":false,\"IPv6\":false}]},"
  " {\"name\":\"Home PMS\",\"product\":\"Plex Media Server\",\"provides\":\"server,player\","
  "  \"clientIdentifier\":\"" MACHINE "\",\"productVersion\":\"1.41.0\",\"owned\":true,"
  "  \"accessToken\":\"owned-srv-token\",\"connections\":["
  "   {\"protocol\":\"https\",\"address\":\"10.0.0.5\",\"port\":32400,\"uri\":\"https://10-0-0-5.hash.plex.direct:32400\","
  "    \"local\":true,\"relay\":false,\"IPv6\":false},"
  "   {\"protocol\":\"https\",\"address\":\"198.51.100.2\",\"port\":18321,\"uri\":\"https://198-51-100-2.hash.plex.direct:18321/\","
  "    \"local\":false,\"relay\":false,\"IPv6\":false},"
  "   {\"protocol\":\"https\",\"address\":\"relay.plex.direct\",\"port\":8443,\"uri\":\"https://relay.plex.direct:8443\","
  "    \"local\":false,\"relay\":true,\"IPv6\":false},"
  "   {\"protocol\":\"ftp\",\"address\":\"x\",\"port\":1,\"uri\":\"ftp://nope\",\"local\":true,\"relay\":false}]}]";

static const char SECOES[] =
  "{\"MediaContainer\":{\"size\":4,\"Directory\":[{\"key\":\"1\",\"type\":\"movie\",\"title\":\"Movies\"},"
  "{\"key\":\"2\",\"type\":\"show\",\"title\":\"TV \\\"Shows\\\"\"},{\"key\":\"3\",\"type\":\"artist\",\"title\":\"Music\"},"
  "{\"key\":5,\"type\":\"movie\",\"title\":\"Numeric key\"}]}}";

static const char ITENS[] =
  "{\"MediaContainer\":{\"size\":3,\"totalSize\":57,\"Metadata\":["
  "{\"ratingKey\":\"101\",\"guid\":\"plex://movie/5d77\",\"type\":\"movie\",\"title\":\"Movie One\",\"year\":1999,"
  " \"summary\":\"Overview one\",\"rating\":7.8,\"contentRating\":\"R\",\"duration\":7200000,\"viewOffset\":3600000,"
  " \"thumb\":\"/library/metadata/101/thumb/17\",\"art\":\"/library/metadata/101/art/17\","
  " \"Genre\":[{\"tag\":\"Drama\"},{\"tag\":\"Thriller\"}],"
  " \"Guid\":[{\"id\":\"imdb://tt0000101\"},{\"id\":\"tmdb://5101\"},{\"id\":\"tvdb://301\"}],"
  " \"Image\":[{\"alt\":\"x\",\"type\":\"coverPoster\",\"url\":\"/a\"},{\"alt\":\"x\",\"type\":\"clearLogo\",\"url\":\"/library/metadata/101/clearLogo/17\"}]},"
  "{\"ratingKey\":102,\"type\":\"movie\",\"title\":\"Movie Two\",\"year\":2005,\"duration\":5400000,\"Guid\":[{\"id\":\"tmdb://5102\"}]},"
  "{\"ratingKey\":\"201\",\"type\":\"show\",\"title\":\"Show One\",\"year\":2020,\"Guid\":[{\"id\":\"imdb://tt0000201\"}]},"
  "{\"ratingKey\":\"999\",\"type\":\"artist\",\"title\":\"Not video\"}]}}";

static const char DETALHE[] =
  "{\"MediaContainer\":{\"size\":1,\"Metadata\":[{\"ratingKey\":\"101\",\"type\":\"movie\",\"title\":\"Movie One\","
  "\"year\":1999,\"duration\":7200000,\"Role\":[{\"tag\":\"Actor One\",\"role\":\"Lead\",\"thumb\":\"https://image.example/a.jpg\"},"
  "{\"tag\":\"Actor Two\",\"role\":\"Support\",\"thumb\":\"/library/metadata/9/thumb/1\"}],"
  "\"Director\":[{\"tag\":\"Dir One\"},{\"tag\":\"Dir Two\"}]}]}}";

static const char EPISODIOS[] =
  "{\"MediaContainer\":{\"size\":3,\"Metadata\":["
  "{\"ratingKey\":\"301\",\"type\":\"episode\",\"parentIndex\":1,\"index\":1,\"title\":\"Pilot\",\"duration\":2700000,"
  " \"thumb\":\"/library/metadata/301/thumb/17\",\"originallyAvailableAt\":\"2020-01-02\",\"summary\":\"S1E1\"},"
  "{\"ratingKey\":\"311\",\"type\":\"episode\",\"parentIndex\":2,\"index\":1,\"title\":\"Return\",\"duration\":2700000},"
  "{\"ratingKey\":\"399\",\"type\":\"episode\",\"title\":\"No numbers\"}]}}";

static const char FONTES[] =
  "{\"MediaContainer\":{\"size\":1,\"Metadata\":[{\"ratingKey\":\"101\",\"type\":\"movie\",\"duration\":7200000,\"Media\":["
  "{\"id\":501,\"duration\":7200000,\"width\":1920,\"height\":1080,\"audioChannels\":6,\"audioCodec\":\"eac3\","
  " \"videoCodec\":\"hevc\",\"videoResolution\":\"1080\",\"container\":\"mkv\",\"Part\":[{\"id\":901,"
  "  \"key\":\"/library/parts/901/1700000000/file.mkv\",\"file\":\"/srv/private/Movie.mkv\",\"size\":12345678901,"
  "  \"container\":\"mkv\",\"Stream\":[{\"streamType\":1,\"codec\":\"hevc\",\"colorTrc\":\"smpte2084\",\"DOVIPresent\":false},"
  "  {\"streamType\":2,\"codec\":\"eac3\",\"channels\":6}]}]},"
  "{\"id\":502,\"height\":2160,\"audioChannels\":8,\"audioCodec\":\"truehd\",\"videoCodec\":\"hevc\",\"container\":\"mp4\","
  " \"Part\":[{\"id\":902,\"key\":\"/library/parts/902/1700000001/file.mp4\",\"size\":999,"
  "  \"Stream\":[{\"streamType\":1,\"codec\":\"hevc\",\"DOVIPresent\":true}]}]},"
  "{\"id\":503,\"container\":\"mkv\",\"Part\":[{\"id\":903,\"key\":\"http://evil.example/steal\",\"size\":1}]},"
  "{\"id\":504,\"container\":\"mkv\",\"Part\":[{\"id\":904,\"key\":\"/library/parts/904/1/a b.mkv\"}]}]}]}}";

static void testarParsers(void) {
  PxConta c = contaFixture();
  char id[64], cod[8], tok[96];
  int exp, i;
  PxServidor srv[4];
  PxBiblioteca bib[8];
  CatItem *it = malloc(sizeof(CatItem) * 8), *det = malloc(sizeof *det);
  CatEp *eps = malloc(sizeof(CatEp) * 8);
  SrvIdx idx;
  int total = 0;
  PxPlayback *pb = malloc(sizeof *pb);

  // --- PIN answers
  assert(px_ler_pin(PIN_NOVO, strlen(PIN_NOVO), id, sizeof id, cod, sizeof cod, &exp, tok, sizeof tok) == 0);
  assert(!strcmp(id, "123456") && !strcmp(cod, "WXYZ") && exp == 900 && !tok[0]);
  assert(px_ler_pin(PIN_LIGADO, strlen(PIN_LIGADO), id, sizeof id, cod, sizeof cod, &exp, tok, sizeof tok) == 1);
  assert(!strcmp(tok, "plexacct-from-fixture") && exp == 412);
  assert(px_ler_pin("{\"errors\":[]}", 13, id, sizeof id, cod, sizeof cod, &exp, tok, sizeof tok) == PX_ERR_FORMATO);
  { const char *largo = "{\"id\":1,\"code\":\"ABCD\",\"authToken\":\"toolongtoken\"}";
    assert(px_ler_pin(largo, strlen(largo), id, sizeof id, cod, sizeof cod, &exp, tok, 4) == PX_ERR_FORMATO); }   // a token that does not fit is refused, not truncated

  // --- resources: only servers; connection order local http raw, local uri, remote, relay
  i = px_ler_recursos(RECURSOS, strlen(RECURSOS), srv, 4);
  assert(i == 2);
  assert(!strcmp(srv[0].nome, "Shared Box") && !srv[0].dono && srv[0].nCon == 1);
  assert(!strcmp(srv[1].nome, "Home PMS") && srv[1].dono && !strcmp(srv[1].id, MACHINE));
  assert(srv[1].nCon == 3);                       // the ftp:// connection is dropped
  assert(!strcmp(srv[1].token, "owned-srv-token"));
  {
    char cand[PX_CON_MAX * 2][320];
    int n = px_candidatas(&srv[1], cand, PX_CON_MAX * 2);
    assert(n == 4);
    assert(!strcmp(cand[0], "http://10.0.0.5:32400"));
    assert(!strcmp(cand[1], "https://10-0-0-5.hash.plex.direct:32400"));
    assert(!strcmp(cand[2], "https://198-51-100-2.hash.plex.direct:18321"));     // trailing '/' stripped
    assert(!strcmp(cand[3], "https://relay.plex.direct:8443"));                   // relay last
    n = px_candidatas(&srv[0], cand, PX_CON_MAX * 2);
    assert(n == 1 && !strncmp(cand[0], "https://203-0-113-9", 19));
  }
  assert(px_ler_recursos("{}", 2, srv, 4) == PX_ERR_FORMATO);

  // --- identity / user
  {
    const char *idj = "{\"MediaContainer\":{\"size\":0,\"machineIdentifier\":\"" MACHINE "\",\"version\":\"1.41.0.8992\"}}";
    char ver[24];
    assert(px_ler_identidade(idj, strlen(idj), id, sizeof id, ver, sizeof ver) == PX_OK);
    assert(!strcmp(id, MACHINE) && !strcmp(ver, "1.41.0.8992"));
    assert(px_ler_identidade("{\"MediaContainer\":{}}", 21, id, sizeof id, ver, sizeof ver) == PX_ERR_FORMATO);
    { const char *u = "{\"id\":7,\"username\":\"someone\",\"title\":\"Some One\",\"email\":\"private@example.invalid\"}";
      assert(px_ler_usuario(u, strlen(u), id, sizeof id) == PX_OK && !strcmp(id, "Some One"));
      u = "{\"username\":\"handle\",\"email\":\"private@example.invalid\"}";
      assert(px_ler_usuario(u, strlen(u), id, sizeof id) == PX_OK && !strcmp(id, "handle")); }
  }

  // --- libraries: movie/show only, escapes decoded, numeric keys accepted
  i = px_ler_bibliotecas(SECOES, strlen(SECOES), bib, 8);
  assert(i == 3);
  assert(!strcmp(bib[0].id, "1") && !strcmp(bib[0].tipo, "movie") && !strcmp(bib[0].nome, "Movies"));
  assert(!strcmp(bib[1].tipo, "series") && !strcmp(bib[1].nome, "TV \"Shows\""));
  assert(!strcmp(bib[2].id, "5"));

  // --- items
  i = px_ler_itens(&c, ITENS, strlen(ITENS), it, 8, &total);
  assert(i == 3 && total == 57);                   // the artist is skipped
  assert(!strcmp(it[0].imdb, "tt0000101") && !strcmp(it[0].tipo, "movie"));      // a Guid: the catalogue title
  { CatItem *op = malloc(sizeof *op);                                            // no Guid: the opaque server id
    static const char SEM[] = "{\"MediaContainer\":{\"Metadata\":[{\"ratingKey\":\"103\",\"type\":\"movie\",\"title\":\"X\"}]}}";
    assert(px_ler_itens(&c, SEM, strlen(SEM), op, 1, NULL) == 1 && !strcmp(op->imdb, "px:01234567.103"));
    assert(jfid_e(op->imdb) && idbase_len(op->imdb) == strlen(op->imdb));
    free(op); }
  assert(!strcmp(it[0].titulo, "Movie One") && !strcmp(it[0].meta, "1999 · 120 min"));
  assert(it[0].nota == 78 && !strcmp(it[0].classificacao, "R") && !strcmp(it[0].genero, "Drama · Thriller"));
  assert(it[0].progresso == 50 && it[0].restanteMin == 60);
  assert(strstr(it[0].poster, "/photo/:/transcode?width=300&height=450") &&
         strstr(it[0].poster, "url=%2Flibrary%2Fmetadata%2F101%2Fthumb%2F17"));
  assert(strstr(it[0].backdrop, "width=1280") && strstr(it[0].logo, "clearLogo"));
  assert(!strcmp(it[0].origem, "plex"));
  // Home row items with a Guid ARE the catalogue title (imdb first, else tmdb).
  assert(!strcmp(it[0].imdb, "tt0000101") && !strcmp(it[1].imdb, "tmdb:5102") && it[1].progresso == 0);
  assert(!strcmp(it[2].tipo, "series") && !strcmp(it[2].meta, "2020"));

  {
    const char editions[] = "{\"MediaContainer\":{\"Metadata\":["
        "{\"ratingKey\":\"151\",\"type\":\"movie\",\"editionTitle\":\"Theatrical\",\"Guid\":[{\"id\":\"imdb://tt0000101\"}]} ,"
        "{\"ratingKey\":\"152\",\"type\":\"movie\",\"editionTitle\":\"Extended\",\"Guid\":[{\"id\":\"imdb://tt0000101\"}]},"
        "{\"ratingKey\":\"153\",\"type\":\"movie\",\"editionTitle\":\"Director's Cut\",\"Guid\":[{\"id\":\"imdb://tt0000153\"}]},"
        "{\"ratingKey\":\"154\",\"type\":\"movie\",\"editionTitle\":\"IMAX\",\"Guid\":[{\"id\":\"tmdb://5154\"}]},"
        "{\"ratingKey\":\"155\",\"type\":\"movie\",\"Guid\":[{\"id\":\"tmdb://5155\"}]},"
        "{\"ratingKey\":\"156\",\"type\":\"movie\",\"editionTitle\":\"Extended\",\"Guid\":[{\"id\":\"tmdb://5155\"}]}]}}";
    assert(px_ler_itens(&c, editions, sizeof editions - 1, it, 8, NULL) == 6);
    assert(!strcmp(it[0].imdb, "px:01234567.151") && !strcmp(it[0].servidorEdicao, "Theatrical"));
    assert(!strcmp(it[1].imdb, "px:01234567.152") && !strcmp(it[1].servidorEdicao, "Extended"));
    assert(!strcmp(it[2].imdb, "tt0000153") && !strcmp(it[2].servidorEdicao, "Director's Cut"));
    assert(!strcmp(it[3].imdb, "tmdb:5154") && !strcmp(it[3].servidorEdicao, "IMAX"));
    assert(!strcmp(it[4].imdb, "px:01234567.155") && !it[4].servidorEdicao[0]);
    assert(!strcmp(it[5].imdb, "px:01234567.156") && !strcmp(it[5].servidorEdicao, "Extended"));
  }

  // --- the matching index: imdb + tmdb + tvdb, the show is typed 's', the artist skipped
  srvidx_iniciar(&idx);
  i = px_ler_indice(ITENS, strlen(ITENS), NULL, &idx, &total);
  assert(i == 4 && idx.n == 3 && total == 57);
  assert(!strcmp(idx.v[0].imdb, "tt0000101") && idx.v[0].tmdb == 5101 && idx.v[0].tvdb == 301 &&
         idx.v[0].tipo == 'm' && !strcmp(idx.v[0].item, "101") && idx.v[0].ano == 1999);
  assert(!idx.v[1].imdb[0] && idx.v[1].tmdb == 5102 && !strcmp(idx.v[1].item, "102"));
  assert(idx.v[2].tipo == 's' && !strcmp(idx.v[2].imdb, "tt0000201") && idx.v[2].tmdb == 0);
  assert(idx.v[0].tituloHash == srvidx_titulo_hash("movie one"));
  { int k = px_ler_indice(EPISODIOS, strlen(EPISODIOS), "201", &idx, NULL);
    assert(k == 3 && srvidx_n_eps(&idx, "201") == 2 && srvidx_achar_ep(&idx, "201", 2, 1) >= 0); }   // "No numbers" skipped

  // --- title ids and GUID matching
  { char imdb[16]; long tmdb; int t, e;
    assert(px_id_titulo("tt0000101", imdb, &tmdb, &t, &e) && !strcmp(imdb, "tt0000101") && !tmdb && !t && !e);
    assert(px_id_titulo("tt0000201:2:5", imdb, &tmdb, &t, &e) && t == 2 && e == 5 && !strcmp(imdb, "tt0000201"));
    assert(px_id_titulo("tmdb:5102", imdb, &tmdb, &t, &e) && tmdb == 5102 && !imdb[0]);
    assert(px_id_titulo("tmdb:1399:1:3", imdb, &tmdb, &t, &e) && tmdb == 1399 && t == 1 && e == 3);
    assert(!px_id_titulo("kitsu:123", imdb, &tmdb, &t, &e));
    assert(!px_id_titulo("px:01234567.101", imdb, &tmdb, &t, &e));          // our own ids are not external ids
    assert(!px_id_titulo("jf:0f1e2d3c.abc", imdb, &tmdb, &t, &e));
    assert(!px_id_titulo("tt12345678901234", imdb, &tmdb, &t, &e));
    assert(!px_id_titulo("ttabc", imdb, &tmdb, &t, &e) && !px_id_titulo("tt1:x", imdb, &tmdb, &t, &e));
    assert(!px_id_titulo("", imdb, &tmdb, &t, &e) && !px_id_titulo(NULL, imdb, &tmdb, &t, &e));
    assert(srvidx_achar(&idx, "tt0000101", 0, 0, 'm') == 0);
    assert(srvidx_achar(&idx, "tt0000101", 0, 0, 's') == -1);               // a movie id never matches a show
    assert(srvidx_achar(&idx, "", 5102, 0, 'm') == 1);                      // tmdb only
    assert(srvidx_achar(&idx, "tt0000999", 5101, 0, 'm') == 0);             // unknown imdb, known tmdb
    assert(srvidx_achar(&idx, "tt0000201", 0, 0, 's') == 2);
    assert(srvidx_achar(&idx, "tt0000201", 7201, 0, 'm') == -1);
    assert(srvidx_achar(&idx, "", 0, 0, 'm') == -1);
  }
  srvidx_limpar(&idx);

  // --- detail: cast, directors; a server-path photo is dropped (it would need the token)
  assert(px_ler_detalhe(&c, DETALHE, strlen(DETALHE), det) == PX_OK);
  assert(det->nElenco == 2 && !strcmp(det->elenco[0].nome, "Actor One") && !strcmp(det->elenco[0].papel, "Lead"));
  assert(!strncmp(det->elenco[0].foto, "https://", 8) && !det->elenco[1].foto[0]);
  assert(!strcmp(det->direcao, "Dir One, Dir Two"));
  assert(px_ler_detalhe(&c, "{\"MediaContainer\":{}}", 21, det) == PX_ERR_FORMATO);

  // --- episodes
  i = px_ler_episodios(&c, EPISODIOS, strlen(EPISODIOS), eps, 8);
  assert(i == 2);
  assert(eps[0].temporada == 1 && eps[0].episodio == 1 && !strcmp(eps[0].nome, "Pilot") && !strcmp(eps[0].duracao, "45 min"));
  assert(!strcmp(eps[0].data, "02/01/2020") && !strcmp(eps[0].vid, "px:01234567.301") && strstr(eps[0].thumb, "width=640"));
  assert(eps[1].temporada == 2 && !strcmp(eps[1].vid, "px:01234567.311"));
  { char rk[24];
    assert(px_ler_episodio_rk(EPISODIOS, strlen(EPISODIOS), 2, 1, rk, sizeof rk) == 1 && !strcmp(rk, "311"));
    assert(px_ler_episodio_rk(EPISODIOS, strlen(EPISODIOS), 3, 1, rk, sizeof rk) == 0);
    assert(px_ler_episodio_rk("{}", 2, 1, 1, rk, sizeof rk) == PX_ERR_FORMATO); }

  // --- playback sources: 2 usable versions (+1 HLS for the first), bad part keys refused.
  // Version 2 has TrueHD: this TV (webOS) does not open it, so it is NEVER
  // offered as direct play — only as direct stream (video copied, audio converted).
  assert(px_ler_fontes(&c, "101", FONTES, strlen(FONTES), NULL, pb) == PX_OK);
  assert(pb->n == 3);
  assert(pb->sessao[0].metodo == PX_METODO_DIRETO && pb->sessao[1].metodo == PX_METODO_STREAM &&
         pb->sessao[2].metodo == PX_METODO_STREAM);
  assert(!strcmp(pb->sessao[0].url, "http://plex.example:32400/library/parts/901/1700000000/file.mkv?X-Plex-Token=tok-fixture"));
  assert(strstr(pb->sessao[1].url, "/video/:/transcode/universal/start.m3u8?path=%2Flibrary%2Fmetadata%2F101&mediaIndex=0"));
  assert(strstr(pb->sessao[1].url, "protocol=hls") && strstr(pb->sessao[1].url, pb->sessao[1].sessaoId));
  assert(pb->sessao[2].midia == 1 && strstr(pb->sessao[2].url, "start.m3u8") && strstr(pb->sessao[2].url, "mediaIndex=1"));
  assert(pb->sessao[0].duracaoMs == 7200000 && !strcmp(pb->sessao[0].ratingKey, "101"));
  assert(!strcmp(pb->fonte[0].provedor, "Plex") && pb->fonte[0].altura == 1080 && !pb->fonte[0].mp4);
  assert(!strcmp(pb->fonte[0].rotulo, "1080p · Direct play") && !strcmp(pb->fonte[1].rotulo, "1080p · HLS"));
  assert(!strcmp(pb->fonte[1].bingeGroup, "plex|DirectStream") && !strcmp(pb->fonte[0].bingeGroup, "plex|DirectPlay"));
  assert(strstr(pb->fonte[0].descricao, "HEVC · HDR10 · EAC3 5.1 · MKV"));
  assert(pb->fonte[2].altura == 2160 && pb->fonte[2].dolbyVision && !pb->fonte[2].mp4 && strstr(pb->fonte[2].descricao, "Dolby Vision"));
  // The server refused version 1 (decision): no direct play for it either.
  { signed char d[PX_FONTES_MAX] = { PX_DEC_NAO, PX_DEC_DESCONHECIDO };
    assert(px_ler_fontes(&c, "101", FONTES, strlen(FONTES), d, pb) == PX_OK);
    assert(pb->n == 2 && pb->sessao[0].metodo == PX_METODO_STREAM && pb->sessao[1].metodo == PX_METODO_STREAM);
    d[0] = PX_DEC_DESCONHECIDO;   // unknown keeps the TV's own verdict
    assert(px_ler_fontes(&c, "101", FONTES, strlen(FONTES), d, pb) == PX_OK && pb->sessao[0].metodo == PX_METODO_DIRETO); }
  // On the desktop build HEVC is not declared: nothing is direct, and the HLS
  // entries are a full transcode.
  jellyfin_backend_definir(JF_BACKEND_HOST);
  assert(px_ler_fontes(&c, "101", FONTES, strlen(FONTES), NULL, pb) == PX_OK);
  assert(pb->n == 2 && pb->sessao[0].metodo == PX_METODO_TRANSCODE && !strcmp(pb->fonte[0].bingeGroup, "plex|Transcode"));
  jellyfin_backend_definir(JF_BACKEND_WEBOS);
  assert(px_ler_fontes(&c, "101", FONTES, strlen(FONTES), NULL, pb) == PX_OK);
  // Media info: the SELECTED audio/subtitle decide, and the decision parser.
  { PxMidiaInfo m[4];
    static const char SEL[] = "{\"MediaContainer\":{\"Metadata\":[{\"Media\":[{\"container\":\"mkv\",\"videoCodec\":\"h264\","
      "\"audioCodec\":\"ac3\",\"Part\":[{\"Stream\":[{\"streamType\":2,\"codec\":\"truehd\",\"selected\":true},"
      "{\"streamType\":3,\"codec\":\"pgs\",\"selected\":true}]}]},"
      "{\"container\":\"mpegts\",\"videoCodec\":\"h264\",\"audioCodec\":\"aac\",\"Part\":[{\"Stream\":["
      "{\"streamType\":3,\"codec\":\"srt\",\"selected\":true}]}]}]}]}}";
    assert(px_ler_midias(SEL, strlen(SEL), m, 4) == 2);
    assert(!strcmp(m[0].acod, "truehd") && !strcmp(m[0].leg, "pgs") && !px_direto_suportado(JF_BACKEND_WEBOS, &m[0]));
    snprintf(m[0].acod, sizeof m[0].acod, "ac3");
    assert(!px_direto_suportado(JF_BACKEND_WEBOS, &m[0]));            // PGS alone still refuses
    m[0].leg[0] = 0;
    assert(px_direto_suportado(JF_BACKEND_WEBOS, &m[0]));
    assert(px_direto_suportado(JF_BACKEND_TPK, &m[1]));               // mpegts is "ts", srt is fine
    snprintf(m[1].acod, sizeof m[1].acod, "dca");
    assert(!px_direto_suportado(JF_BACKEND_ANDROID, &m[1]) && !px_direto_suportado(JF_BACKEND_WGT, &m[1]));
    { char pe[600];
      assert(px_perfil_extra(JF_BACKEND_TPK, pe, sizeof pe) && strstr(pe, "add-direct-play-profile") &&
             strstr(pe, "mpegts") && strstr(pe, "hevc") && !strstr(pe, "dca") && !strstr(pe, "truehd"));
      assert(!px_perfil_extra(JF_BACKEND_WGT, pe, sizeof pe)); }
    assert(px_ler_decisao("{\"MediaContainer\":{\"directPlayDecisionCode\":1000}}", 50) == PX_DEC_DIRETO);
    assert(px_ler_decisao("{\"MediaContainer\":{\"directPlayDecisionCode\":3000}}", 50) == PX_DEC_NAO);
    { static const char PD[] = "{\"MediaContainer\":{\"Metadata\":[{\"Media\":[{\"Part\":[{\"decision\":\"directplay\"}]}]}]}}";
      assert(px_ler_decisao(PD, strlen(PD)) == PX_DEC_DIRETO); }
    assert(px_ler_decisao("{\"MediaContainer\":{}}", 21) == PX_DEC_DESCONHECIDO);
    assert(px_ler_decisao("<xml/>", 6) == PX_DEC_DESCONHECIDO); }
  assert(pb->fonte[0].tamanhoBytes == 12345678901ull && !pb->fonte[1].tamanhoBytes);
  assert(pb->fonte[0].tamanhoMB > 0 && pb->fonte[1].tamanhoMB > 0);
  for (i = 0; i < pb->n; i++)
    assert(!strstr(pb->fonte[i].descricao, "/srv/private") && !strstr(pb->fonte[i].url, "evil.example") &&
           !strstr(pb->fonte[i].url, "a b"));
  assert(px_ler_fontes(&c, "101", "{\"MediaContainer\":{\"Metadata\":[{}]}}", 37, NULL, pb) == PX_ERR_FORMATO);
  assert(px_ms(0) == 0 && px_ms(-3) == 0 && px_ms(1.5) == 1500 && px_ms(1e300) > 0);

  // --- id namespaces: px: is a personal-server id for every privacy gate
  assert(jfid_e("px:01234567.101") && jfid_e("em:01234567.101") && jfid_e("jf:01234567.101"));
  assert(!jfid_e("tt0000101") && !jfid_e("p") && !jfid_e("px") && !jfid_e(NULL) && !jfid_e("tmdb:1"));
  { char tag[JFID_TAG + 1], item[JFID_ITEM + 1], out[JFID_MAX];
    assert(jfid_montar_p(JFID_PREFIXO_PLEX, out, sizeof out, MACHINE, "101") && !strcmp(out, "px:01234567.101"));
    assert(jfid_partes_p(JFID_PREFIXO_PLEX, out, tag, item) && !strcmp(tag, "01234567") && !strcmp(item, "101"));
    assert(!jfid_partes_p(JFID_PREFIXO_PLEX, "jf:01234567.101", tag, item));   // namespaces never cross
    assert(!jfid_partes("px:01234567.101", tag, item));
    assert(!jfid_partes_p(JFID_PREFIXO_EMBY, "px:01234567.101", tag, item)); }
  free(it); free(det); free(eps); free(pb);
  printf("plex parsers ok\n");
}

// ------------------------------------------------------------- integration
static int nuncaCancela(void *u) { (void)u; return 0; }
static int sempreCancela(void *u) { (void)u; return 1; }

static int plex_consultar_t(const char *id, const char *tipo, int (*cc)(void *), void *ctx, Stream **l) {
  return plex_consultar(id, tipo, NULL, 0, cc, ctx, l);
}

#define SERVER_PLAYBACK_PLEX
#include "server_playback.inc"

static void integracao(void) {
  char det[160], *ev;
  PxEstado e;
  CatItem *itens = malloc(sizeof(CatItem) * PX_FIL_MAX * PX_POR_FILEIRA);
  CatFileira fils[PX_FIL_MAX];
  int nItens = 0, nf;
  unsigned long long fim;
  Stream *lista = NULL;
  int n = 0, r;
  char alvo[JFID_MAX];
  struct stat st;
  char arq[640];

  plex_carregar();
  assert(plex_estado(det, sizeof det) == PX_EST_SEM_CONTA && !plex_conectado());
  assert(!plex_fontes_pedir("px:01234567.101") && plex_fontes_colher("px:01234567.101", &lista, &n) == PX_FONTES_FALHOU);

  // ---- PIN flow: the code shows up, then the link completes the sign-in
  assert(plex_entrar());
  assert(esperarEstado(PX_EST_CODIGO, 3000) == PX_EST_CODIGO);
  fim = ms() + 3000;
  det[0] = 0;
  while (ms() < fim && strcmp(det, "WXYZ")) { plex_estado(det, sizeof det); dormir(20); }
  assert(!strcmp(det, "WXYZ"));
  assert(!plex_entrar());                          // already in flow: refused, no second pin
  e = esperarEstado(PX_EST_CONECTADO, 15000);
  assert(e == PX_EST_CONECTADO);
  assert(plex_conectado() && !strcmp(plex_servidor_nome(), "Home PMS") && !strcmp(plex_usuario(), "Some One"));
  assert(plex_n_servidores() == 1);
  { char *c = controle("counts");
    assert(strstr(c, "\"pins\": 1") && strstr(c, "\"polls\": 2"));     // exactly 2 polls: linked on the second
    free(c); }

  // The token file: 0600, holds both tokens, and exists.
  snprintf(arq, sizeof arq, "%s/plex-p1.txt", dirDados);
  assert(stat(arq, &st) == 0 && (st.st_mode & 077) == 0);
  { char *t = dados_ler("plex-p1.txt");
    assert(t && strstr(t, "tokc=plexacct-token-0001") && strstr(t, "toks=plexsrv-token-0001"));
    free(t); }

  // ---- Home rows
  fim = ms() + 8000;
  nf = 0;
  while (ms() < fim) {
    nf = plex_fileiras_copiar(itens, PX_FIL_MAX * PX_POR_FILEIRA, fils, PX_FIL_MAX, &nItens);
    if (nf == 2 && plex_indice_n() == 5) break;
    dormir(30);
  }
  assert(nf == 2 && nItens == 5);                  // movies + shows; the music library is skipped
  assert(!strcmp(fils[0].titulo, "Movies · Plex") && !strcmp(fils[0].chave, "plex_1") && fils[0].n == 3);
  assert(!strcmp(fils[1].titulo, "TV Shows · Plex") && fils[1].ini == 3 && !strcmp(fils[1].tipo, "series"));
  assert(plex_chave_fileira(fils[0].chave) && !plex_chave_fileira("cinemeta_movie_top"));
  assert(!strcmp(itens[0].imdb, "tt0000101") && itens[0].progresso == 50 && !strcmp(itens[2].imdb, "px:01234567.103"));
  assert(plex_indice_n() == 5 && plex_casamento_ativo());   // 3 movies + 2 shows
  assert(partialShowHistoryCalls == 0);
  assert(servidores_visto("tt0000201", "series") == 0);
  assert(servidores_visto("tt0000202", "series") == 1);
  { int i;
    for (i = 0; i < nHistVistos; i++)
      if (!strcmp(histId[i], "tt0000202")) break;
    assert(i < nHistVistos); }
  printf("partial show stays unwatched; completed show reaches history and watched state\n");

  { int total;
    assert(plex_pagina("plex_collections", 0, 60, itens, 60, &total, NULL) == 1 && !strcmp(itens[0].tipo, "group"));
    assert(plex_pagina("plex_group_4001", 0, 60, itens, 60, &total, NULL) == 2 && !strcmp(itens[0].imdb, "tt0000101"));
    assert(plex_pagina("plex_playlists", 0, 60, itens, 60, &total, NULL) == 1 && !strcmp(itens[0].tipo, "list"));
    assert(plex_pagina("plex_list_5001", 1, 60, itens, 60, &total, NULL) == 1 && total == 2);
    assert(plex_pagina("plex_list_invalid", 0, 60, itens, 60, &total, NULL) < 0);
    int raw = 0;
    assert(plex_pagina("plex_list_5002", 0, 2, itens, 60, &total, &raw) == 1);
    assert(raw == 2 && total == 3 && itens[0].temporada == 1 && itens[0].episodio == 2);
    CatEp playlistEps[16];
    int playlistN = plex_ficha(&itens[0], playlistEps, 16);

    assert(playlistN == 4);
    assert(itens[0].temporada == 1 && itens[0].episodio == 2);
    assert(plex_pagina("plex_list_5002", raw, 2, itens, 60, &total, &raw) == 1);
    assert(raw == 1 && !strcmp(itens[0].imdb, "tt0000101"));
  }

  // ---- title page of a server-native item
  { CatItem *x = calloc(1, sizeof *x);
    CatEp *eps = calloc(32, sizeof *eps);
    snprintf(x->imdb, sizeof x->imdb, "px:01234567.101");
    snprintf(x->tipo, sizeof x->tipo, "movie");
    assert(plex_ficha(x, eps, 32) == 0);
    assert(x->nElenco == 2 && !strcmp(x->direcao, "Dir One") && !strcmp(x->imdb, "px:01234567.101"));
    memset(x, 0, sizeof *x);
    snprintf(x->imdb, sizeof x->imdb, "px:01234567.201");
    snprintf(x->tipo, sizeof x->tipo, "series");
    assert(plex_ficha(x, eps, 32) == 4);
    assert(x->nTemporadas == 3 && x->temporadas[0] == 1 && x->temporadas[1] == 2 && x->temporadas[2] == 0);
    snprintf(x->imdb, sizeof x->imdb, "px:deadbeef.201");                      // another server: refused
    assert(plex_ficha(x, eps, 32) == -1);
    free(x); free(eps); }

  // ---- sources of a server-native item
  snprintf(alvo, sizeof alvo, "px:01234567.101");
  assert(plex_fontes_pedir(alvo));
  fim = ms() + 5000;
  while ((r = plex_fontes_colher(alvo, &lista, &n)) == PX_FONTES_PENDENTE && ms() < fim) dormir(20);
  // v1 HEVC/EAC3 direct + its HLS, v2 H.264 direct, v3 DTS only as direct stream.
  assert(r == PX_FONTES_PRONTO && n == 4 && lista);
  assert(!strcmp(lista[0].provedor, "Plex") && strstr(lista[0].url, "/library/parts/901/"));
  assert(strstr(lista[2].url, "/library/parts/902/") && strstr(lista[3].url, "start.m3u8") &&
         strstr(lista[3].url, "mediaIndex=2") && !strstr(lista[3].url, "/library/parts/903/"));
  { char *c = controle("counts"); assert(strstr(c, "\"decisions\": 2")); free(c); }   // none for the DTS version
  assert(strstr(lista[0].url, "http://127.0.0.1:"));                           // the LAN raw-http connection won the probe
  free(lista); lista = NULL;
  assert(!plex_fontes_pedir("px:deadbeef.101"));                               // wrong server: refused, never fetched
  assert(plex_fontes_colher("px:deadbeef.101", &lista, &n) == PX_FONTES_FALHOU && !lista);
  { char *c = controle("counts"); assert(strstr(c, "\"probe\": 1")); free(c); }    // one probe: the first candidate answered

  // ---- matched sources on a REGULAR catalogue title
  assert(plex_consultar_t("tt0000101", "movie", nuncaCancela, NULL, &lista) == 4);
  assert(lista && strstr(lista[0].url, "/library/parts/901/") && !strcmp(lista[0].provedor, "Home PMS"));
  { char url0[2048]; snprintf(url0, sizeof url0, "%s", lista[0].url); free(lista); lista = NULL;
    // check-ins for that matched source: start, no progress before 10 s, pause, stop
    plex_reproducao_tick(url0, 0, 7200, 0);                                    // not playing yet: nothing
    plex_reproducao_tick("https://addon.example/x.mp4", 1, 7200, 1);           // unknown URL ignored
    plex_reproducao_tick(url0, 1, 7200, 1);                                    // started
    plex_reproducao_tick(url0, 2, 7200, 1);                                    // < 10 s: no progress
    plex_reproducao_tick(url0, 3, 7200, 0);                                    // pause, immediate
    plex_reproducao_fim(url0, 5, 7200);                                        // stopped
    plex_reproducao_tick(url0, 6, 7200, 1);                                    // session gone
    fim = ms() + 4000;
    while (plex_relatorios_pendentes() && ms() < fim) dormir(20);
    assert(!plex_relatorios_pendentes());
    ev = controle("events");
    assert(conta(ev, "\"state\": \"playing\"") == 1 && conta(ev, "\"state\": \"paused\"") == 1 &&
           conta(ev, "\"state\": \"stopped\"") == 1);
    assert(strstr(ev, "\"time\": \"1000\"") && strstr(ev, "\"time\": \"5000\"") && strstr(ev, "\"dur\": \"7200000\""));
    assert(!strstr(ev, "transcode-stop"));
    free(ev); }
  assert(plex_consultar_t("tmdb:5102", "movie", nuncaCancela, NULL, &lista) == 4 && lista);   // tmdb-only match
  free(lista); lista = NULL;
  assert(plex_consultar_t("tt0000201:1:2", "series", nuncaCancela, NULL, &lista) == 4 && lista);   // episode 302 resolved
  free(lista); lista = NULL;
  assert(plex_consultar_t("tt0000201:2:1", "tv", nuncaCancela, NULL, &lista) == 4);
  free(lista); lista = NULL;
  int specialN = plex_consultar_t("tt0000201:0:5", "series", nuncaCancela, NULL, &lista);

  assert(specialN == 4 && lista);
  free(lista); lista = NULL;
  { PlexPreparo *p = plex_preparo_capturar(); assert(p && plex_preparo_atual(p));
    sessaoTeste++;                  // token renewed: same owner, same query
    assert(plex_preparo_atual(p));
    assert(plex_preparo_consultar(p, "tt0000201:0:5", "series", nuncaCancela, NULL, &lista) == 4 && lista);
    for (int i = 0; i < 4; i++) plex_reproducao_fim(lista[i].url, 0, 0);
    free(lista); lista = NULL;
    plex_preparo_liberar(p);
    p = plex_preparo_capturar(); assert(p);
    int nextN = plex_preparo_consultar(p, "tt0000201:2:0", "series", nuncaCancela, NULL, &lista);
    assert(nextN == 4 && lista);
    free(lista); lista = NULL;
    baseTeste = ++sessaoTeste;      // another owner
    assert(!plex_preparo_atual(p));
    assert(plex_preparo_consultar(p, "tt0000201:2:0", "series", nuncaCancela, NULL, &lista) == -1 && !lista);
    plex_preparo_liberar(p); }
  assert(plex_consultar_t("tt0000201:2:0", "series", nuncaCancela, NULL, &lista) == 4 && lista);
  free(lista); lista = NULL;
  assert(plex_consultar_t("tt0000201:3:1", "series", nuncaCancela, NULL, &lista) == 0 && !lista);  // no such episode
  assert(plex_consultar_t("tt0000201", "movie", nuncaCancela, NULL, &lista) == 0);                  // a show is not a movie
  assert(plex_consultar_t("tt9999999", "movie", nuncaCancela, NULL, &lista) == 0);                  // not on the server
  assert(plex_consultar_t("kitsu:12", "series", nuncaCancela, NULL, &lista) == 0);                  // not an external id
  assert(plex_consultar_t("tt0000101", "movie", sempreCancela, NULL, &lista) == -1 && !lista);
  // Last rule: no Guid at all, title + year from the page that asked (±1 year).
  assert(plex_consultar_t("tt4444444", "movie", nuncaCancela, NULL, &lista) == 0);
  assert(plex_consultar("tt4444444", "movie", "No External Id", 2011, nuncaCancela, NULL, &lista) == 4 && lista);
  free(lista); lista = NULL;
  assert(plex_consultar("tt4444444", "movie", "No External Id", 2013, nuncaCancela, NULL, &lista) == 0);
  { SrvAchado a;
    assert(plex_tem("tt0000101", "movie", &a) && !strcmp(a.servidor, "Home PMS") && !strcmp(a.tipoSrv, "Plex") &&
           a.altura == 1080 && a.hdr == SRVIDX_HDR_HDR10 && a.local);
    assert(plex_tem("px:01234567.101", "movie", NULL));
    assert(plex_tem("tt0000201:1:2", "series", NULL) && !plex_tem("tt0000201", "movie", NULL)); }
  { char arqIdx[700]; struct stat sx;
    snprintf(arqIdx, sizeof arqIdx, "%s/srvidx-p1-px.txt", dirDados);
    assert(stat(arqIdx, &sx) == 0); }

  // ---- the server refuses direct play of version 1: only its HLS entry stays
  free(controle("refuse?media=0"));
  assert(plex_consultar_t("tt0000101", "movie", nuncaCancela, NULL, &lista) == 3);
  assert(strstr(lista[0].url, "start.m3u8") && strstr(lista[0].url, "mediaIndex=0") &&
         strstr(lista[1].url, "/library/parts/902/"));
  free(lista); lista = NULL;
  free(controle("refuse?media="));
  // ---- transcode check-in ends with an explicit stop for the encoder
  assert(plex_consultar_t("tt0000101", "movie", nuncaCancela, NULL, &lista) == 4);
  { char urlT[2048]; snprintf(urlT, sizeof urlT, "%s", lista[1].url); free(lista); lista = NULL;
    assert(strstr(urlT, "start.m3u8"));
    plex_reproducao_tick(urlT, 1, 7200, 1);
    plex_reproducao_fim(urlT, 9, 7200);
    fim = ms() + 4000;
    while (plex_relatorios_pendentes() && ms() < fim) dormir(20);
    ev = controle("events");
    assert(strstr(ev, "transcode-stop"));
    free(ev); }

  // "Testar conexao" per click (PR #880 r3): a background refresh in flight
  // answers 200 AFTER the click; the click's own refresh gets 503 and ends
  // as a failure. Then a 401 takes the one re-resolve, which carries the
  // click's id to the refresh it queues (OK at the end, never "pending").
  { int ok = -1;
    unsigned s0 = plex_bibliotecas_probe(&ok), s1, id, id2;
    assert(plex_teste_bibliotecas_estado(0, &ok) == 1 && ok == 0);
    free(controle("sections?slow=1.5"));
    plex_recarregar_bibliotecas();
    dormir(400);                                  // the slow 200 is on the server now
    id = plex_testar_bibliotecas();
    assert(id != 0);
    free(controle("sections?fail=503&n=1&slow=1"));   // the click's own request: 503, 1 s later
    assert(plex_teste_bibliotecas_estado(id, &ok) == 0);
    fim = ms() + 6000;
    while ((s1 = plex_bibliotecas_probe(&ok)) == s0 && ms() < fim) dormir(10);
    assert(s1 != s0 && ok == 1);                  // the background refresh finished with 200...
    assert(plex_teste_bibliotecas_estado(id, &ok) == 0);   // ...and did not answer for the click
    fim = ms() + 6000;
    while (!plex_teste_bibliotecas_estado(id, &ok) && ms() < fim) dormir(10);
    ok = -1; assert(plex_teste_bibliotecas_estado(id, &ok) == 1 && ok == 0);
    assert(plex_conectado());
    free(controle("sections?fail=401&n=1"));
    id2 = plex_testar_bibliotecas();
    assert(id2 && id2 != id);
    fim = ms() + 15000;
    while (!plex_teste_bibliotecas_estado(id2, &ok) && ms() < fim) dormir(20);
    ok = -1; assert(plex_teste_bibliotecas_estado(id2, &ok) == 1 && ok == 1);
    ok = -1; assert(plex_teste_bibliotecas_estado(id, &ok) == 1 && ok == 0);
    assert(plex_conectado());
    printf("[teste] testar conexao: recarga 200 em voo nao responde pelo clique; 401 re-resolve leva o id\n"); }

  // PR #880 r4 (P1): the automatic re-resolve keeps its mark. A server that keeps
  // answering 401 gets ONE re-resolve per failure chain, and the click ends as a
  // failure (it used to loop re-resolve -> 401 -> re-resolve until 401 stopped).
  { int ok = -1, sec0 = contagem("sections"), res0 = contagem("resources"), s;
    unsigned id;
    free(controle("sections?fail=401&n=3"));
    id = plex_testar_bibliotecas();
    assert(id);
    fim = ms() + 15000;
    while (!plex_teste_bibliotecas_estado(id, &ok) && ms() < fim) dormir(20);
    ok = -1; assert(plex_teste_bibliotecas_estado(id, &ok) == 1 && ok == 0);
    dormir(300);                                  // nothing else may be queued behind it
    assert(contagem("resources") == res0 + 1);    // one re-resolve...
    assert(contagem("sections") == sec0 + 2);     // ...and one retry, then it gives up
    free(controle("sections?fail=0&n=0"));
    s = (int)plex_bibliotecas_probe(&ok);
    plex_recarregar_bibliotecas();
    fim = ms() + 6000;
    while ((int)plex_bibliotecas_probe(&ok) == s && ms() < fim) dormir(10);
    assert(ok == 1 && plex_conectado());
    printf("[teste] r4: 401 persistente: um re-resolve automatico, sem laco\n"); }

  // PR #880 r4 (P1): a cancel (account re-accepted -> avancarComPlaybackLocked)
  // ends the probe the worker is RUNNING at once, as a failure, never "pending".
  { int ok = -1, perfil, sec0 = contagem("sections");
    unsigned id, g, s;
    PxConta cx;
    free(controle("sections?slow=3"));
    id = plex_testar_bibliotecas();
    assert(id);
    fim = ms() + 3000;
    while (contagem("sections") == sec0 && ms() < fim) dormir(10);   // the slow request is on the server
    assert(plex_teste_bibliotecas_estado(id, &ok) == 0);
    s = plex_bibliotecas_probe(&ok);
    g = px_setup_conta(&cx, &perfil);
    assert(px_setup_aceitar(&cx, perfil, g));
    ok = -1; assert(plex_teste_bibliotecas_estado(id, &ok) == 1 && ok == 0);
    apagarConta(&cx);
    fim = ms() + 8000;
    while (plex_bibliotecas_probe(&ok) == s && ms() < fim) dormir(10);
    assert(ok == 1);
    ok = -1; assert(plex_teste_bibliotecas_estado(id, &ok) == 1 && ok == 0);   // the worker's late return changed nothing
    printf("[teste] r4: cancelar conclui o probe em execucao (falha, nunca pendente)\n"); }

  // PR #880 r4 (P1): the refresh's /library/onDeck runs on the worker's job, so
  // a cancel does not wait for it (the next refresh starts right away).
  { int ok = -1, perfil, od0 = contagem("ondeck");
    unsigned g, s;
    unsigned long long t0;
    PxConta cx;
    free(controle("ondeck?slow=6"));
    s = plex_bibliotecas_probe(&ok);
    plex_recarregar_bibliotecas();
    fim = ms() + 6000;
    while (contagem("ondeck") == od0 && ms() < fim) dormir(10);       // the slow onDeck is on the server
    assert(contagem("ondeck") == od0 + 1);
    g = px_setup_conta(&cx, &perfil);
    t0 = ms();
    assert(px_setup_aceitar(&cx, perfil, g));
    apagarConta(&cx);
    fim = ms() + 12000;
    while (plex_bibliotecas_probe(&ok) == s && ms() < fim) dormir(10);
    assert(plex_bibliotecas_probe(&ok) != s && ok == 1);
    if (ms() - t0 >= 3000) fprintf(stderr, "onDeck cancel took %llu ms\n", ms() - t0);
    assert(ms() - t0 < 3000);                    // not the 6 s of the cancelled onDeck
    printf("[teste] r4: o onDeck da recarga usa o job do worker e cai no cancelamento\n"); }

  // ---- profile switch: nothing of profile 1 survives in profile 2, and it comes back
  perfilAtivo = 2;
  plex_perfil_trocou();
  assert(plex_estado(det, sizeof det) == PX_EST_SEM_CONTA && !plex_conectado());
  assert(plex_fileiras_copiar(itens, PX_FIL_MAX * PX_POR_FILEIRA, fils, PX_FIL_MAX, &nItens) == 0);
  assert(plex_indice_n() == 0 && !plex_casamento_ativo());
  assert(plex_consultar_t("tt0000101", "movie", nuncaCancela, NULL, &lista) == 0);
  perfilAtivo = 1;
  plex_perfil_trocou();
  assert(plex_conectado());                                                     // loaded from plex-p1.txt, no new PIN
  assert(plex_indice_n() >= 5 && plex_tem("tt0000101", "movie", NULL));        // the index came back from disk, at once
  // #617: episodes restored from disk are refetched once — cached flags may be stale.
  { SrvEp e2[8]; char *ct = controle("counts");
    int antes = atoi(strstr(ct, "\"leaves\": ") + 10); free(ct);
    assert(plex_episodios("tt0000201", e2, 8) > 0);
    ct = controle("counts");
    assert(atoi(strstr(ct, "\"leaves\": ") + 10) == antes + 1);
    free(ct); }
  // watched without lastViewedAt reached the catalogue as "unknown" (ms 1, never "now")
  { int i;
    for (i = 0; i < nHistVistos; i++)
      if (!strcmp(histId[i], "tt0000101")) break;
    assert(i < nHistVistos && histMs[i] == 1); }
  fim = ms() + 8000;
  { int incr = 0;
    while (ms() < fim && !incr) {
      char *c = controle("counts"), *q = strstr(c, "\"incr\": ");
      incr = q && atoi(q + 8) > 0;
      free(c);
      if (!incr) dormir(30);
    }
    assert(incr); }                                                              // the reload asked only what changed
  assert(plex_indice_n() >= 5);

  testarPlaybackPlex();

  // ---- >6 libraries (PX_FIL_MAX=32) & #617 Plex bidirectional scrobble/unscrobble + manual tokenConta
  { free(controle("sections?n=10"));
    plex_recarregar_bibliotecas();
    fim = ms() + 5000;
    while ((nf = plex_fileiras_copiar(itens, PX_FIL_MAX * PX_POR_FILEIRA, fils, PX_FIL_MAX, &nItens)) < 10 && ms() < fim)
      dormir(20);
    assert(nf >= 10 && nf <= PX_FIL_MAX);
    free(controle("sections?n=0"));
    plex_recarregar_bibliotecas();
    for (fim = ms() + 5000; plex_fileiras_copiar(itens, PX_FIL_MAX * PX_POR_FILEIRA, fils, PX_FIL_MAX, &nItens) != 2 && ms() < fim;)
      dormir(20); }
  { PxConta manual = {0};
    snprintf(manual.tokenConta, sizeof manual.tokenConta, "keep-acct-token");
    assert(px_setup_manual(&manual, "http://127.0.0.1:1", NULL) != PX_OK);
    assert(!strcmp(manual.tokenConta, "keep-acct-token")); }
  { unsigned long long wfim; struct stat xs; char ppath[700]; SrvAchado av;
    #define PX_VISTO(id, tp) (plex_tem((id), (tp), &av) ? av.visto : -1)
    assert(plex_marcar_visto("tmdb:5102", "movie", NULL, 0, 1) > 0);
    for (wfim = ms() + 4000; plex_visto_pendentes() && ms() < wfim;) dormir(20);
    assert(plex_visto_pendentes() == 0 && PX_VISTO("tmdb:5102", "movie") == 1);
    ev = controle("events");
    assert(strstr(ev, "\"state\": \"scrobble\"") && strstr(ev, "\"rk\": \"102\""));
    free(ev);
    assert(plex_marcar_visto("tmdb:5102", "movie", NULL, 0, 0) > 0);
    for (wfim = ms() + 4000; plex_visto_pendentes() && ms() < wfim;) dormir(20);
    assert(plex_visto_pendentes() == 0 && PX_VISTO("tmdb:5102", "movie") == 0);
    ev = controle("events"); assert(strstr(ev, "\"state\": \"unscrobble\"")); free(ev);
    free(controle("played?fail=1"));
    assert(plex_marcar_visto("tmdb:5102", "movie", NULL, 0, 1) > 0);
    dormir(200);
    dados_caminho(ppath, sizeof ppath, "srvvisto-p1-px-01234567.txt");
    assert(plex_visto_pendentes() >= 1 && stat(ppath, &xs) == 0);
    free(controle("played?fail=0"));
    plex_sincronizar_visto();
    for (wfim = ms() + 4000; plex_visto_pendentes() && ms() < wfim;) dormir(20);
    assert(plex_visto_pendentes() == 0 && stat(ppath, &xs) != 0);
    assert(PX_VISTO("tt0000101", "movie") == 1);
    free(controle("played?rk=101&v=0&updated=1700009999"));
    nHistDesmarcados = 0;
    plex_recarregar_bibliotecas();
    for (wfim = ms() + 5000; PX_VISTO("tt0000101", "movie") != 0 && ms() < wfim;) dormir(20);
    assert(PX_VISTO("tt0000101", "movie") == 0 && nHistDesmarcados >= 1);
    #undef PX_VISTO
  }

  { PxConta c;
    int perfil;
    PxPlayback *edicao = malloc(sizeof *edicao);
    assert(edicao);
    px_setup_conta(&c, &perfil);
    assert(px_fontes(&c, NULL, "101", edicao) == PX_OK && edicao->n >= 3);
    assert(!strcmp(edicao->sessao[0].edicao, "Director’s Cut"));
    assert(!strcmp(edicao->sessao[0].midiaId, "501"));
    int achou = 0;
    for (int k = 0; k < edicao->n; k++) {
      if (edicao->sessao[k].midia == 1) {
        assert(!strcmp(edicao->sessao[k].midiaId, "502") &&
               strstr(edicao->fonte[k].descricao, "Director’s Cut"));
        achou = 1;
      }
    }
    assert(achou);
    free(edicao);
  }

  // ---- sign out: file gone, state clean
  plex_esquecer();
  assert(plex_estado(det, sizeof det) == PX_EST_SEM_CONTA && !plex_conectado());
  assert(stat(arq, &st) != 0);
  assert(plex_fileiras_copiar(itens, PX_FIL_MAX * PX_POR_FILEIRA, fils, PX_FIL_MAX, &nItens) == 0);

  // ---- cancel: polling stops
  assert(plex_entrar());
  assert(esperarEstado(PX_EST_CODIGO, 3000) == PX_EST_CODIGO);
  plex_cancelar_entrada();
  assert(plex_estado(det, sizeof det) == PX_EST_SEM_CONTA);
  dormir(2500);                                                                 // let the worker notice
  { char *c = controle("counts");
    const char *p = strstr(c, "\"polls\": ");
    int antes = p ? atoi(p + 9) : -1;
    free(c);
    dormir(PXPIN_INTERVALO_MS * 2 + 500);
    c = controle("counts");
    p = strstr(c, "\"polls\": ");
    if (!(p && atoi(p + 9) == antes)) fprintf(stderr, "antes=%d depois=%s\n", antes, p ? p : "?");
    assert(p && atoi(p + 9) == antes);                                          // no poll after cancel
    free(c); }

  // ---- account logout wipes every profile file
  perfilAtivo = 3;
  plex_perfil_trocou();
  { char nome[700];
    FILE *f;
    snprintf(nome, sizeof nome, "%s/plex-p3.txt", dirDados);
    f = fopen(nome, "w"); assert(f); fputs("tokc=x\ntoks=y\nbase=http://x\nsid=ab\n", f); fclose(f); }
  plex_esquecer_todos();
  snprintf(arq, sizeof arq, "%s/plex-p3.txt", dirDados);
  assert(stat(arq, &st) != 0);
  free(itens);
  printf("integration ok\n");
}

int main(int argc, char **argv) {
  assert(argc >= 3);
  snprintf(raiz, sizeof raiz, "%s", argv[1]);
  snprintf(dirDados, sizeof dirDados, "%s", argv[2]);
  // A TV backend: the desktop build declares no HEVC, so nothing would be
  // direct play there (that case is pinned in testarParsers).
  jellyfin_backend_definir(JF_BACKEND_WEBOS);
  testarPin();
  testarParsers();
  integracao();
  plex_encerrar();
  printf("plex: all ok\n");
  return 0;
}
