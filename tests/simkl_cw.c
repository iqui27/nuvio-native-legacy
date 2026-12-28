// Simkl como fonte do "Continuar assistindo" e destino do "+" (issue #110),
// contra uma rede FALSA que responde no formato da documentacao oficial
// (api.simkl.org / simkl.docs.apiary.io). Sem SDL, sem rede.
//
// A rede falsa DESPACHA PELA ROTA e conta cada uma: e o que prova que a
// retomada nao baixa all-items quando /sync/activities nao mudou (a doc ameaca
// suspender o client_id de quem faz isso num timer), e que o "-" fora do Plan
// to Watch conhecido NAO manda nada — /sync/history/remove apagaria o
// historico do titulo.
//
// STDOUT E CAPTURADO e conferido no fim: o token nao pode aparecer no que o
// modulo imprime. O progresso do proprio teste sai por stderr.
#include "../src/simkl.h"
#include "nvtmp.h"
#include "../src/ajustes.h"
#include "../src/js.h"
#include "../src/metaprov.h"
#include "../src/provvinculo.h"
#include "../src/rede.h"
#include "../src/simklbib.h"
#include <stdint.h>
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TOKEN "TOKEN-SIMKL-SEGREDO-110"
#define OK(s) fprintf(stderr, "ok  %s\n", s)

// OS INDICES GRAVADOS nao mudam de sentido. ajustes.txt de quem ja usa o app
// tem "cwFonteLocal 2" (Trakt) e "salvosDestino 1" (Trakt); o valor novo so
// pode ter entrado no fim. O rotulo de cada indice e conferido no .sh, contra
// V_CW_FONTE e V_SALVOS em ajustes.c.
_Static_assert(AJ_CWF_AMBAS == 0 && AJ_CWF_CONTA == 1 && AJ_CWF_TRAKT == 2 &&
               AJ_CWF_SIMKL == 3, "indices de cwFonteLocal mudaram de sentido");
_Static_assert(AJ_SALVOS_LOCAL == 0 && AJ_SALVOS_TRAKT == 1 && AJ_SALVOS_SIMKL == 2,
               "indices de salvosDestino mudaram de sentido");

// ---------------------------------------------------------------- stubs

#ifndef SIMKL_ANIME_FIXTURE
const char *metaprov_idioma(void) { return "en"; }
char *fichameta_ler(const char *key, long ttl) { (void)key; (void)ttl; return NULL; }
// simklprox.c, fake: a page whose list is numbered as TVDB.
#include "../src/simklprox.h"
int simklprox_salvo(const char *imdb, long long simkl, int numero, unsigned visto, SimklProx *r) {
  (void)visto;
  (void)imdb; (void)simkl; (void)numero; memset(r, 0, sizeof *r); return 0;
}
int simklprox_resolver(const SimklProxPedido *p, SimklProx *r) {
  memset(r, 0, sizeof *r);
  if (p->ultimo < 0 || p->eps[p->ultimo].tvdb.e <= 0) return 0;
  r->t = p->eps[p->ultimo].tvdb.t; r->e = p->eps[p->ultimo].tvdb.e + 1;
  return 1;
}
// Optional in simkl.c, but macOS does not link a weak symbol nobody defines.
#include "../src/artereserva.h"
void arte_reserva_still(const char *imdb, int temp, int ep, const char *foto, int absoluto, const char *data) {
  (void)imdb; (void)temp; (void)ep; (void)foto; (void)absoluto; (void)data;
}
void desc_refazer_continuar(void) {}
void cwo_marcar_estreia(const char *id, long long ms) { (void)id; (void)ms; }
#endif

// One file kept for real: the saved library (simklbib.c). The rest of the
// disk stays write-only, as before.
static char bibNome[48], *bibTexto;
static int bibGravacoes;
// And the Simkl anime cache (simklanime.c), for the same reason.
static char *animeTexto;
static int ehBib(const char *nome) { return !strncmp(nome, "simkl-biblioteca-", 17); }
static int ehAnime(const char *nome) { return !strcmp(nome, "simkl-anime.txt"); }
char *dados_ler(const char *nome) {
  if (ehAnime(nome)) return animeTexto ? strdup(animeTexto) : NULL;
  return ehBib(nome) && bibTexto && !strcmp(nome, bibNome) ? strdup(bibTexto) : NULL;
}
int dados_gravar(const char *nome, const char *buf) { (void)nome; (void)buf; return 1; }
int dados_gravar_leve(const char *nome, const char *buf) {
  if (ehAnime(nome)) { free(animeTexto); animeTexto = strdup(buf); return 1; }
  if (!ehBib(nome)) return 1;
  free(bibTexto);
  bibTexto = strdup(buf);
  snprintf(bibNome, sizeof bibNome, "%s", nome);
  bibGravacoes++;
  return 1;
}
int dados_apagar(const char *nome) {
  if (ehBib(nome) && !strcmp(nome, bibNome)) { free(bibTexto); bibTexto = NULL; }
  return 1;
}
#ifndef SIMKL_ANIME_FIXTURE
char *metaprov_meta(const char *tipo, const char *id, int seg, int *prov) {
  (void)tipo; (void)id; (void)seg; (void)prov; return NULL;
}
char *metaprov_meta_cinemeta_com(const char *tipo, const char *id, int seg,
                                 MetaprovGet get, void *ctx,
                                 MetaprovCineResult *result) {
  (void)tipo; (void)id; (void)seg; (void)get; (void)ctx;
  if (result) *result = METAPROV_CINE_RETRY;
  return NULL;
}
void fichameta_gravar(const char *key, const char *body) { (void)key; (void)body; }
#endif
static _Atomic int proximoTeste = 1;
int ajustes_cw_proximo(void) { return proximoTeste; }
int ajustes_cw_minimo(void) { return 1; }
int ajustes_cw_concluido(void) { return 90; }
// Esta bancada nao exercita a importacao de notas do Farol; sem o modulo,
// a sincronizacao opcional fica desligada sem esconder o fluxo de CW/testado.
int farolsinal_importacao_pode(int perfil, FarolNotaOrigem origem,
                               unsigned long long contaSig,
                               char *cursorOut, size_t cursorCap,
                               int *completoOut) {
  (void)perfil; (void)origem; (void)contaSig; (void)cursorOut; (void)cursorCap; (void)completoOut;
  return 0;
}
int farolsinal_importar_notas(int perfil, uint64_t sessao,
                              const FarolNotaSync *itens, int n) {
  (void)perfil; (void)sessao; (void)itens; (void)n;
  return 1;
}
int farolsinal_importacao_marcar(int perfil, uint64_t sessao,
                                 FarolNotaOrigem origem,
                                 unsigned long long contaSig,
                                 const char *cursor, int completo) {
  (void)perfil; (void)sessao; (void)origem; (void)contaSig; (void)cursor; (void)completo;
  return 1;
}
void farol_gosto_atualizado_fundo(void) {}
// Sem pagina de serie aqui (simklvisto.c). Fraca nao basta no macOS, que exige
// a definicao para ligar; simkl_anime_cw.c traz a sua simklvisto_esquecer.
void simklvisto_refazer(void) {}
#ifndef SIMKL_ANIME_FIXTURE
void simklvisto_esquecer(void) {}
#endif
static const char *tokenAtual = "";
const char *simklauth_token(void) { return tokenAtual; }
int simklauth_token_perfil(int perfil, char *dst, size_t tam) {
  (void)perfil;
  if (dst && tam) snprintf(dst, tam, "%s", tokenAtual);
  return tokenAtual[0] != 0;
}
int simklauth_invalidar_se(unsigned long long cred) { (void)cred; tokenAtual = ""; return 1; }
static unsigned long long credGeracao = 1;
unsigned long long simklauth_credencial_copiar(char *dst, size_t tam) {
  if (dst && tam) snprintf(dst, tam, "%s", tokenAtual);
  return credGeracao;
}
int simklauth_perfil(void) { return 2; }
int simklauth_credencial_travar(unsigned long long cred, int perfil, const char *aut) {
  return cred == credGeracao && perfil == 2 && tokenAtual[0] &&
         !strcmp(aut + strlen("Authorization: Bearer "), tokenAtual);
}
void simklauth_credencial_destravar(void) {}
// O vinculo de nota usa a mesma impressao da credencial do modulo real. O
// Diario em si nao entra neste harness: se uma cobertura futura exercitar o
// envio de nota, ela precisa de um journal de teste proprio — nunca de um
// stub que finja sucesso silenciosamente.
#ifndef SIMKL_CW_EMBUTIDO
static const char notaEpocaTeste[] = "00000000-0000-4000-8000-000000000110";
unsigned long long simklauth_nota_copiar(int p, const char *cliente, char *vinculo,
                                       char *tk, size_t tam) {
  if (p != simklauth_perfil() || !tokenAtual[0] || !vinculo ||
      (tk && strlen(tokenAtual) >= tam) ||
      !prov_vinculo("simkl", notaEpocaTeste, tokenAtual, cliente, vinculo)) return 0;
  if (tk) snprintf(tk, tam, "%s", tokenAtual);
  return credGeracao;
}
int diario_provedor_envio_atual(int destino, int perfil, unsigned long long rev,
                                const char *hexDono, const char *vinculo) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono; (void)vinculo;
  assert(!"simkl_cw nao exercita entrega de nota do Diario");
  abort();
  return 0;
}
void diario_provedor_concluir(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono;
  assert(!"simkl_cw nao exercita entrega de nota do Diario");
  abort();
}
void diario_provedor_liberar(int destino, int perfil, unsigned long long rev, const char *hexDono) {
  (void)destino; (void)perfil; (void)rev; (void)hexDono;
  assert(!"simkl_cw nao exercita entrega de nota do Diario");
  abort();
}
#endif
const char *nuvem_simkl_cliente(void) { return "cid-teste"; }
const char *nuvem_simkl_app(void) { return "nuvio"; }
void nuvem_url_escapar(const char *v, char *dst, unsigned tam) { snprintf(dst, tam, "%s", v); }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
// O enfeite real vai ao Cinemeta; aqui devolve o lote como veio.
int trakt_enfeitar_lote(CatItem *saida, int n) { (void)saida; return n; }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_sessao_travar(uint64_t g) { return g == 1; }
void perfis_sessao_destravar(void) {}
int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t g) {
  assert(perfis_sessao_atual(g));
  return trakt_enfeitar_lote(saida, n);
}

// ---------------------------------------------------------------- rede falsa

// Resposta de /sync/playback copiada do exemplo da doc, mais um anime com
// numeracao TVDB, um anime SO com AniDB (tem de sair) e um item sem imdb.
static const char *PLAYBACK =
  "[{\"id\":123,\"progress\":45.5,\"paused_at\":\"2024-01-15T10:30:00.000Z\","
  "\"type\":\"episode\",\"episode\":{\"season\":1,\"episode\":5,\"title\":\"Episode 5\","
  "\"tvdb_season\":1,\"tvdb_number\":5},\"show\":{\"title\":\"Breaking Bad\",\"year\":2008,"
  "\"ids\":{\"simkl\":12345,\"slug\":\"breaking-bad\",\"tmdb\":1429,\"imdb\":\"tt0903747\"}}},"
  "{\"id\":124,\"progress\":75,\"paused_at\":\"2024-01-15T11:15:00.000Z\",\"type\":\"movie\","
  "\"movie\":{\"title\":\"Inception\",\"year\":2010,\"ids\":{\"simkl\":67890,"
  "\"slug\":\"inception\",\"tmdb\":\"27205\",\"imdb\":\"tt1375666\"}}},"
  "{\"id\":125,\"progress\":30,\"paused_at\":\"2024-01-14T09:00:00Z\",\"type\":\"episode\","
  "\"episode\":{\"season\":1,\"number\":40,\"tvdb_season\":2,\"tvdb_number\":3},"
  "\"anime\":{\"title\":\"Attack on Titan\",\"ids\":{\"mal\":16498,\"simkl\":98765,\"imdb\":\"tt2560140\"}}},"
  "{\"id\":126,\"progress\":20,\"paused_at\":\"2024-01-13T09:00:00Z\",\"type\":\"episode\","
  "\"episode\":{\"season\":1,\"number\":7},"
  "\"anime\":{\"title\":\"So AniDB\",\"ids\":{\"mal\":1,\"imdb\":\"tt0000001\"}}},"
  "{\"id\":127,\"progress\":50,\"paused_at\":\"2024-01-12T09:00:00Z\",\"type\":\"movie\","
  "\"movie\":{\"title\":\"Sem imdb\",\"ids\":{\"simkl\":1}}}]";

// /sync/all-items/shows/watching: Breaking Bad (ja pausado — nao pode entrar
// duas vezes), uma serie com proximo episodio mais nova que tudo, uma em dia
// (next_to_watch null) e uma sem imdb.
static const char *WATCHING =
  "{\"shows\":[{\"last_watched_at\":\"2024-01-10T08:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":\"S01E06\",\"show\":{\"title\":\"Breaking Bad\",\"year\":2008,"
  "\"ids\":{\"simkl\":12345,\"imdb\":\"tt0903747\"}}},"
  "{\"last_watched_at\":\"2024-01-20T21:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":\"S02E03\",\"watched_episodes_count\":12,"
  "\"show\":{\"title\":\"Severance\",\"year\":2022,\"ids\":{\"simkl\":9,\"imdb\":\"tt11280740\"}}},"
  "{\"last_watched_at\":\"2024-01-19T21:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":null,\"show\":{\"title\":\"Em dia\",\"ids\":{\"imdb\":\"tt7654321\"}}},"
  "{\"last_watched_at\":\"2024-01-18T21:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":\"S01E02\",\"show\":{\"title\":\"Sem imdb\",\"ids\":{\"simkl\":5}}}]}";

// /sync/all-items/anime/watching: raiz "anime", objeto interno "anime".
// Um anime com proximo episodio, um em dia (null) e um sem imdb.
static const char *WATCHING_ANIME =
  "{\"anime\":[{\"last_watched_at\":\"2024-01-22T21:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":\"S03E04\",\"anime\":{\"title\":\"Frieren\",\"year\":2023,"
  "\"ids\":{\"simkl\":77,\"mal\":52991,\"imdb\":\"tt22248376\"}}},"
  "{\"last_watched_at\":\"2024-01-21T21:00:00Z\",\"status\":\"watching\","
  "\"next_to_watch\":null,\"anime\":{\"title\":\"Em dia\",\"ids\":{\"imdb\":\"tt1111111\"}}},"
  "{\"status\":\"watching\",\"next_to_watch\":\"S01E01\","
  "\"anime\":{\"title\":\"Sem imdb\",\"ids\":{\"simkl\":8}}}]}";

static const char *PTW_FILMES =
  "{\"movies\":[{\"added_to_watchlist_at\":\"2024-01-01T00:00:00Z\",\"status\":\"plantowatch\","
  "\"movie\":{\"title\":\"Dune\",\"year\":2021,\"ids\":{\"simkl\":1,\"imdb\":\"tt1160419\"}}}]}";
static const char *PTW_SERIES =
  "{\"shows\":[{\"status\":\"plantowatch\",\"next_to_watch\":\"S01E01\","
  "\"show\":{\"title\":\"Shogun\",\"year\":2024,\"ids\":{\"imdb\":\"tt2788316\"}}},"
  // O MESMO titulo listado tambem no endpoint de anime: tem de entrar uma vez.
  "{\"status\":\"plantowatch\",\"show\":{\"title\":\"Repetido\","
  "\"ids\":{\"imdb\":\"tt22248376\"}}}]}";
static const char *PTW_ANIME =
  "{\"anime\":[{\"status\":\"plantowatch\","
  "\"anime\":{\"title\":\"Frieren\",\"year\":2023,"
  "\"ids\":{\"mal\":52991,\"imdb\":\"tt22248376\"}}},"
  // #714: Cyberpunk em Plan to Watch MAS com a T1 vista — historico no
  // proprio titulo (last_watched_at) e T2E1 como next_to_watch.
  "{\"status\":\"plantowatch\",\"next_to_watch\":\"S02E01\","
  "\"last_watched_at\":\"2026-10-14T20:00:00Z\","
  "\"anime\":{\"title\":\"Cyberpunk\",\"ids\":{\"imdb\":\"tt12590266\"}}}]}";
static const char *FEITO_ANIME = "{\"anime\":[]}";
// Cenario de lotacao: a fatia pode ser trocada por uma resposta inflada.
static const char *PTW_SERIES_OVR, *PTW_ANIME_OVR;
static const char *ptwSeriesAtiva(void) { return PTW_SERIES_OVR ? PTW_SERIES_OVR : PTW_SERIES; }
static const char *ptwAnimeAtiva(void) { return PTW_ANIME_OVR ? PTW_ANIME_OVR : PTW_ANIME; }
// Titles on hold, dropped, or shows completed: empty unless a test fills them.
static const char *HOLD = "{}", *DROPPED = "{}", *FEITO_SERIES = "{}";
static const char *WATCHED_HISTORY =
  "{\"movies\":[],"
  "\"shows\":[{\"show\":{\"ids\":{\"imdb\":\"tt0903747\"}},\"seasons\":["
    "{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"2026-10-10T12:00:00Z\"},"
    "{\"number\":2}]}]}],"
  "\"anime\":[{\"anime\":{\"ids\":{\"imdb\":\"tt0388629\"}},\"seasons\":["
    "{\"number\":22,\"episodes\":[{\"number\":1122,\"watched_at\":\"2026-10-11T12:00:00Z\"},"
    "{\"number\":1123,\"watched_at\":\"2026-10-12T12:00:00Z\"},"
    "{\"number\":1124}]}]},"
    "{\"anime\":{\"ids\":{\"simkl\":38636,\"tmdb\":37854}},\"seasons\":["
    "{\"number\":22,\"episodes\":[{\"number\":36,\"tvdb_season\":22,"
    "\"tvdb_number\":36,\"watched_at\":\"2026-10-13T12:00:00Z\"}]}]}]}";

static char atividades[200] = "{\"all\":\"2024-01-20T21:00:00Z\"}";

static const char *historicoCorpo;
static void bibEsperar(void);

// The library Simkl answers (/sync/all-items/<type>, one slice of it per
// type; a date_from delta on bare /sync/all-items): the status fixtures above
// (watching, plan to watch, completed) and the watched history, one array per
// type, built when asked so a test can swap a fixture.
// Each item of the fixture's array, with the status of the list it stands for
// when the fixture leaves it out (a status endpoint did not need it).
static void juntarArray(char **dst, size_t *n, const char *corpo, const char *chave,
                        const char *estado) {
  const char *p, *f;
  char st[24];
  for (p = js_array(corpo, NULL, chave); p && *p == '{'; p = js_prox(f)) {
    size_t k, extra;
    f = js_fim(p);
    assert(f);
    k = (size_t)(f - p);
    st[0] = 0;
    js_texto_raiz_em(p, f, "status", st, sizeof st);
    extra = !st[0] && estado ? strlen(estado) + 16 : 0;
    *dst = realloc(*dst, *n + k + extra + 2);
    assert(*dst);
    if (*n) (*dst)[(*n)++] = ',';
    if (extra) {
      *n += (size_t)sprintf(*dst + *n, "{\"status\":\"%s\"%s", estado, k > 2 ? "," : "");
      memcpy(*dst + *n, p + 1, k - 1);
      *n += k - 1;
    } else {
      memcpy(*dst + *n, p, k);
      *n += k;
    }
    (*dst)[*n] = 0;
  }
}
static char *bibliotecaFalsa(void);
// The fixture's "all", followed by a fingerprint of the library it would
// download: as on Simkl, data that changed moves the activities, so a test
// that swaps a fixture sees it after the next check.
static char *atividadesFalsas(void) {
  char all[64] = "", *lib = historicoCorpo ? strdup(historicoCorpo) : bibliotecaFalsa(), *r;
  unsigned h = 2166136261u;
  for (const char *c = lib; c && *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
  free(lib);
  if (!js_texto_raiz(atividades, "all", all, sizeof all)) return strdup(atividades);
  r = malloc(strlen(atividades) + 16);
  sprintf(r, "{\"all\":\"%s~%08x\"}", all, h);
  return r;
}
static char *bibliotecaFalsa(void) {
  static const char *const tipos[3] = { "shows", "anime", "movies" };
  // Hold, dropped and completed first: on Simkl an item has one status, and
  // a test puts a title there to move it out of watching.
  struct { const char *corpo, *estado; } fontes[3][8] = {
    { { HOLD, "hold" }, { DROPPED, "dropped" }, { FEITO_SERIES, "completed" },
      { WATCHING, "watching" }, { ptwSeriesAtiva(), "plantowatch" }, { WATCHED_HISTORY, NULL } },
    { { HOLD, "hold" }, { DROPPED, "dropped" }, { WATCHING_ANIME, "watching" },
      { ptwAnimeAtiva(), "plantowatch" }, { FEITO_ANIME, "completed" }, { WATCHED_HISTORY, NULL } },
    { { HOLD, "hold" }, { DROPPED, "dropped" }, { PTW_FILMES, "plantowatch" },
      { WATCHED_HISTORY, NULL } } };
  size_t tam = 32;
  char *r, *partes[3] = { NULL, NULL, NULL };
  size_t ns[3] = { 0, 0, 0 };
  for (int t = 0; t < 3; t++) {
    for (int f = 0; f < 8 && fontes[t][f].corpo; f++)
      juntarArray(&partes[t], &ns[t], fontes[t][f].corpo, tipos[t], fontes[t][f].estado);
    tam += ns[t] + 16;
  }
  r = malloc(tam);
  snprintf(r, tam, "{\"shows\":[%s],\"anime\":[%s],\"movies\":[%s]}",
           partes[0] ? partes[0] : "", partes[1] ? partes[1] : "", partes[2] ? partes[2] : "");
  for (int t = 0; t < 3; t++) free(partes[t]);
  return r;
}

static int batidas[12];  // activities, playback, watching, ptw filmes, ptw series,
                         // post, delete, outro, anime, watched history,
                         // library delta (date_from), IDs only
// Library deltas (step 2): real-shaped activities, the date_from answer, the
// IDs-only answer, a failing delta, and the date_from last sent.
static const char *atividadesInteiras, *historicoDelta, *historicoSoIds;
static int deltaFalha;
static char ultimoDesde[48];
static char ultimaRota[64], ultimoCorpo[300], ultimaUrl[700];
static int  semBearer, comApiKey;
static void conferirCabecalhos(const char *url, const char *const *cab) {
  int k, bearer = 0;
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url);
  // Os tres parametros que a doc nova chama de obrigatorios, na QUERY.
  assert(strstr(url, "client_id=cid-teste"));
  assert(strstr(url, "app-name=nuvio"));
  assert(strstr(url, "app-version="));
  for (k = 0; cab && cab[k]; k++) {
    if (!strcmp(cab[k], "Authorization: Bearer " TOKEN)) bearer = 1;
    if (!strncasecmp(cab[k], "simkl-api-key", 13)) comApiKey = 1;
  }
  if (!bearer) semBearer = 1;
}

static void rota(const char *url, char *dst, size_t tam) {
  const char *p = strstr(url, "api.simkl.com");
  size_t n;
  assert(p);
  p += strlen("api.simkl.com");
  n = strcspn(p, "?");
  if (n >= tam) n = tam - 1;
  memcpy(dst, p, n); dst[n] = 0;
}

static int perfilRede, trocarNaResposta, perfilHistorySt = 200, libraryFailure;
static int ratingPostStatus;
static int pedidosSettings, pedidosMesPerfil;   // Profile & Stats requests
// History pull: activities fail, Simkl forgotten mid-pull, activities count
// when the library was asked.
static int atividadesFalham, esquecerNoHistorico, atividadesAntes = -1;
static int desconectarNoHistorico;
static const char *perfilHistoryBody = "{\"movies\":[],\"shows\":[],\"anime\":[]}";
// Simkl's max_items (api.simkl.org/guides/sync): `grandeTipo`'s whole list is
// over the cap, and so is its `grandeEstado` list unless only the recorded
// episodes are asked (even then with `grandeSempre`); `deltaGrande` a
// date_from delta. The requests by status
// and with include_all_episodes=original are counted.
static const char *grandeTipo, *grandeEstado;
static int deltaGrande, grandeSempre, pedidosEstado, pedidosOriginal;
static const char *const MAX_ITEMS =
    "{\"error\":\"max_items\",\"code\":400,\"message\":\"Too many items: ...\"}";

// `tipo`'s list of the whole fake library, as /sync/all-items/<tipo> answers
// it; `estado`: only the items with that status (<tipo>/<estado>).
static char *bibliotecaFatia(const char *tudo, const char *tipo, const char *estado) {
  const char *p, *f;
  size_t n, cap = strlen(tudo) + 32;
  char *r = malloc(cap), st[24];
  int itens = 0;
  assert(r);
  n = (size_t)sprintf(r, "{\"%s\":[", tipo);
  for (p = js_array(tudo, NULL, tipo); p && *p == '{'; p = js_prox(f)) {
    f = js_fim(p);
    assert(f);
    st[0] = 0;
    js_texto_raiz_em(p, f, "status", st, sizeof st);
    if (estado && strcmp(st, estado)) continue;
    if (itens++) r[n++] = ',';
    memcpy(r + n, p, (size_t)(f - p));
    n += (size_t)(f - p);
  }
  memcpy(r + n, "]}", 3);
  return r;
}

char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  char r[64];
  (void)s;
  conferirCabecalhos(url, cab);
  rota(url, r, sizeof r);
  snprintf(ultimaRota, sizeof ultimaRota, "%s", r);
  *st = 200;
  if (libraryFailure && !strcmp(r, "/sync/all-items/shows/plantowatch")) {
    *st = 400; return NULL;
  }
  if (perfilRede && !strcmp(r, "/users/settings")) {
    pedidosSettings++;
    if (trocarNaResposta == 1) { tokenAtual = "OUTRO-TOKEN-FALSO"; credGeracao++; }
    return strdup("{\"user\":{\"name\":\"Identidade Simkl\"}}");
  }
  // The profile's own month request (no library); the library's pull asks
  // include_all_episodes=yes and goes on below.
  if (perfilRede && !strcmp(r, "/sync/all-items/all/all") &&
      strstr(url, "include_all_episodes=original")) {
    assert(strstr(url, "episode_watched_at=yes"));
    pedidosMesPerfil++;
    if (trocarNaResposta == 2) { tokenAtual = "OUTRO-TOKEN-FALSO"; credGeracao++; }
    *st = perfilHistorySt;
    return perfilHistoryBody ? strdup(perfilHistoryBody) : NULL;
  }
  if (!strcmp(r, "/sync/activities")) {
    batidas[0]++;
    if (atividadesFalham) {
      *st = atividadesFalham == 2 ? 0 : atividadesFalham == 3 ? 429 : 503;
      return *st ? strdup("<html>busy</html>") : NULL;
    }
    if (atividadesInteiras) return strdup(atividadesInteiras);
    return atividadesFalsas();
  }
  if (!strcmp(r, "/sync/playback"))                     { batidas[1]++; return strdup(PLAYBACK); }
  if (!strcmp(r, "/sync/all-items") && strstr(url, "extended=simkl_ids_only")) {
    batidas[11]++;
    if (historicoSoIds) return strdup(historicoSoIds);
  }
  // The library's own requests: no paging (all-items has none), the episode
  // history with its dates and TVDB placement, English titles.
  // A delta: the whole library in one request on bare /sync/all-items (the
  // sync guide's path for an app with several types; not all/all), date_from
  // as activities wrote it.
  assert(!(!strcmp(r, "/sync/all-items/all/all") && strstr(url, "include_all_episodes=yes")));
  if (!strcmp(r, "/sync/all-items") && strstr(url, "date_from=")) {
    const char *d = strstr(url, "date_from=");
    size_t k;
    assert(strstr(url, "extended=full_anime_seasons") && strstr(url, "episode_watched_at=yes") &&
           strstr(url, "next_watch_info=yes") &&
           strstr(url, "episode_tvdb_id=yes") && strstr(url, "language=en") &&
           strstr(url, "include_all_episodes=yes") &&
           !strstr(url, "page=") && !strstr(url, "limit="));
    k = strcspn(d + 10, "&");
    batidas[10]++;
    snprintf(ultimoDesde, sizeof ultimoDesde, "%.*s", (int)k, d + 10);
    if (deltaFalha) { *st = 500; return NULL; }
    if (deltaGrande) { *st = 400; return strdup(MAX_ITEMS); }
    if (historicoDelta) return strdup(historicoDelta);
    // No delta fixture: the whole library, counted as a pull.
    batidas[9]++;
    atividadesAntes = batidas[0];
    if (esquecerNoHistorico) simkl_esquecer();
    if (libraryFailure) { *st = 400; return NULL; }
    return historicoCorpo ? strdup(historicoCorpo) : bibliotecaFalsa();
  }
  if (!strncmp(r, "/sync/all-items/", 16)) {
    const char *resto = r + 16, *barra = strchr(resto, '/');
    char tipo[16] = "";
    if (!barra) snprintf(tipo, sizeof tipo, "%s", resto);
    else if ((size_t)(barra - resto) < sizeof tipo)
      snprintf(tipo, sizeof tipo, "%.*s", (int)(barra - resto), resto);
    if ((!barra && (!strcmp(tipo, "shows") || !strcmp(tipo, "anime") ||
                    !strcmp(tipo, "movies"))) ||
        (grandeTipo && !strcmp(tipo, grandeTipo))) {
      assert(strstr(url, "extended=full_anime_seasons") && strstr(url, "episode_watched_at=yes") &&
           strstr(url, "next_watch_info=yes") &&
             strstr(url, "episode_tvdb_id=yes") && strstr(url, "language=en") &&
             !strstr(url, "page=") && !strstr(url, "limit="));
      assert(strstr(url, "include_all_episodes=yes") ||
             strstr(url, "include_all_episodes=original"));
    }
    // The whole library: one type after the other, shows first (counted as
    // the pull), status by status for a type over max_items.
    if (grandeTipo && !strcmp(tipo, grandeTipo)) {
      char *tudo = historicoCorpo ? strdup(historicoCorpo) : bibliotecaFalsa(), *fatia;
      if (!barra) { free(tudo); *st = 400; return strdup(MAX_ITEMS); }
      pedidosEstado++;
      if (strstr(url, "include_all_episodes=original")) pedidosOriginal++;
      if (grandeEstado && !strcmp(barra + 1, grandeEstado) &&
          (grandeSempre || !strstr(url, "include_all_episodes=original"))) {
        free(tudo); *st = 400;
        return strdup("{\"error\":\"max_items\",\"code\":400,"
                      "\"message\":\"Too many episodes: ...\"}");
      }
      fatia = bibliotecaFatia(tudo, tipo, barra + 1);
      free(tudo);
      return fatia;
    }
    if (!barra && (!strcmp(tipo, "shows") || !strcmp(tipo, "anime") || !strcmp(tipo, "movies"))) {
      char *tudo, *fatia;
      assert(strstr(url, "include_all_episodes=yes") && !strstr(url, "date_from="));
      if (!strcmp(tipo, "shows")) {
        batidas[9]++;
        atividadesAntes = batidas[0];
        if (esquecerNoHistorico) simkl_esquecer();
      }
      if (libraryFailure) { *st = 400; return strdup("{\"error\":\"bad_request\",\"code\":400}"); }
      tudo = historicoCorpo ? strdup(historicoCorpo) : bibliotecaFalsa();
      fatia = bibliotecaFatia(tudo, tipo, NULL);
      if (desconectarNoHistorico && !strcmp(tipo, "movies")) {
        tokenAtual = "";
        credGeracao++;
        simklbib_apagar(2);
      }
      free(tudo);
      return fatia;
    }
  }
  if (!strcmp(r, "/sync/all-items/shows/watching"))     { batidas[2]++; return strdup(WATCHING); }
  if (!strcmp(r, "/sync/all-items/movies/plantowatch")) { batidas[3]++; return strdup(PTW_FILMES); }
  if (!strcmp(r, "/sync/all-items/shows/plantowatch"))  { batidas[4]++; return strdup(ptwSeriesAtiva()); }
  // Anime e um terceiro tipo: /anime/<estado>, raiz "anime".
  if (!strncmp(r, "/sync/all-items/anime/", 22)) {
    batidas[8]++;
    if (!strcmp(r, "/sync/all-items/anime/watching"))    return strdup(WATCHING_ANIME);
    if (!strcmp(r, "/sync/all-items/anime/plantowatch")) return strdup(ptwAnimeAtiva());
    if (!strcmp(r, "/sync/all-items/anime/completed"))   return strdup(FEITO_ANIME);
  }
  batidas[7]++;
  *st = 404;
  return strdup("{\"error\":\"id_err\",\"code\":404}");
}

#include "library639_http.inc"

char *rede_postar_st(const char *url, int s, const char *const *cab,
                     const char *corpo, int *st) {
  char r[64];
  (void)s;
  conferirCabecalhos(url, cab);
  rota(url, r, sizeof r);
  snprintf(ultimaRota, sizeof ultimaRota, "%s", r);
  snprintf(ultimoCorpo, sizeof ultimoCorpo, "%s", corpo ? corpo : "");
  batidas[5]++;
  *st = !strcmp(r, "/sync/add-to-list") ? 201 : 200;
  if ((!strcmp(r, "/sync/ratings") || !strcmp(r, "/sync/ratings/remove")) && ratingPostStatus)
    *st = ratingPostStatus;
  return strdup("{\"added\":{},\"not_found\":{\"movies\":[],\"shows\":[]}}");
}

char *rede_apagar(const char *url, int s, const char *const *cab, int *st) {
  char r[64];
  (void)s;
  conferirCabecalhos(url, cab);
  rota(url, r, sizeof r);
  snprintf(ultimaRota, sizeof ultimaRota, "%s", r);
  batidas[6]++;
  *st = 204;
  return strdup("");
}

static int totalBatidas(void) {
  int i, t = 0;
  for (i = 0; i < 12; i++) t += batidas[i];
  return t;
}

// As escritas saem num fio; espera o estado sair de PENDENTE (ate 2 s).
static int esperarEscrita(void) {
  int i;
  for (i = 0; i < 200 && simkl_lista_estado() == SMK_OP_PENDENTE; i++) usleep(10000);
  usleep(20000);   // o fio solta a trava logo depois de publicar o estado
  return simkl_lista_estado();
}

// ---------------------------------------------------------------- casos

static void semVinculo(void) {
  CatItem v[12];
  tokenAtual = "";
  assert(!simkl_ativo());
  // A frase honesta sai so quando a opcao e o Simkl.
  assert(simkl_aviso_sem_vinculo(1) && !strcmp(simkl_aviso_sem_vinculo(1), "Vincule o Simkl em Ajustes"));
  assert(simkl_aviso_sem_vinculo(0) == NULL);
  // E nenhum pedido sai sem token.
  assert(simkl_continuar(v, 12) == 0);
  assert(simkl_plantowatch(v, 12) == 0);
  assert(simkl_lista_tipo("tt1375666", "movie", 1) == 0);
  assert(simkl_lista_estado() == SMK_OP_FALHA);
  assert(simkl_playback_remover("tt1375666") == 0);
  assert(totalBatidas() == 0);
  tokenAtual = TOKEN;
  assert(simkl_aviso_sem_vinculo(1) == NULL);
  OK("opcao Simkl sem vinculo: \"Vincule o Simkl em Ajustes\" e zero pedidos");
}

static void leitores(void) {
  CatItem v[12];
  long long ids[12];
  int n = simkl_ler_playback(PLAYBACK, v, ids, 12);
  assert(n == 3);   // anime so-AniDB e item sem imdb ficam fora
  assert(!strcmp(v[0].imdb, "tt0903747:1:5") && !strcmp(v[0].tipo, "series"));
  assert(v[0].temporada == 1 && v[0].episodio == 5 && v[0].progresso == 45);
  assert(!strcmp(v[0].titulo, "Breaking Bad") && !strcmp(v[0].nomeEpisodio, "Episode 5"));
  assert(ids[0] == 123 && v[0].retomadoMs > 0);
  assert(!strcmp(v[1].imdb, "tt1375666") && !strcmp(v[1].tipo, "movie"));
  assert(v[1].progresso == 75 && ids[1] == 124 && !strcmp(v[1].meta, "2010"));
  assert(v[1].retomadoMs > v[0].retomadoMs);   // 11:15 depois de 10:30
  // Anime: numeracao TVDB (2x3), nao a do AniDB (1x40).
  assert(!strcmp(v[2].imdb, "tt2560140:2:3") && ids[2] == 125);
  OK("playback: serie, filme e anime (TVDB) viram itens; AniDB puro e sem imdb ficam fora");
  {
    const char *especiais =
      "[{\"progress\":50,\"episode\":{\"tvdb_season\":0,\"tvdb_number\":1},\"show\":{\"ids\":{\"imdb\":\"tt12409194\"}}},"
      "{\"progress\":50,\"episode\":{\"season\":0,\"number\":2},\"show\":{\"ids\":{\"imdb\":\"tt12409194\"}}},"
      "{\"progress\":50,\"episode\":{\"season\":1,\"number\":77,\"tvdb_season\":0,\"tvdb_number\":3},\"anime\":{\"ids\":{\"imdb\":\"tt12409194\"}}},"
      "{\"progress\":50,\"episode\":{\"season\":1,\"number\":77,\"tvdb_number\":3},\"anime\":{\"ids\":{\"imdb\":\"tt12409194\"}}},"
      "{\"progress\":50,\"episode\":{\"number\":1},\"show\":{\"ids\":{\"imdb\":\"tt12409194\"}}}]";
    n = simkl_ler_playback(especiais, v, ids, 12);
    assert(n == 3);
    for (int i = 0; i < n; i++) {
      char id[64]; snprintf(id, sizeof id, "tt12409194:0:%d", i + 1);
      assert(!strcmp(v[i].imdb, id) && !strcmp(v[i].tipo, "series"));
      assert(v[i].temporada == 0 && v[i].episodio == i + 1);
    }
    assert(simkl_ler_assistindo("{\"shows\":[{\"next_to_watch\":\"S00E06\",\"show\":{\"ids\":{\"imdb\":\"tt12409194\"}}}]}", v, 12) == 1);
    assert(v[0].temporada == 0 && v[0].episodio == 6 && !strcmp(v[0].imdb, "tt12409194:0:6"));
  }
  OK("#556: Simkl preserva S00 explicito, sem inventar mapeamento TVDB ausente");


  n = simkl_ler_assistindo(WATCHING, v, 12);
  assert(n == 2);   // "em dia" (null) e sem imdb ficam fora
  assert(!strcmp(v[0].imdb, "tt0903747:1:6") && v[0].progresso == 0);
  assert(!strcmp(v[1].imdb, "tt11280740:2:3") && v[1].temporada == 2 && v[1].episodio == 3);
  assert(!strcmp(v[1].titulo, "Severance") && v[1].retomadoMs > v[0].retomadoMs);
  // E a resposta do endpoint de ANIME, pelo mesmo leitor (raiz "anime").
  n = simkl_ler_assistindo(WATCHING_ANIME, v, 12);
  assert(n == 2 && !strcmp(v[0].imdb, "tt22248376:3:4") && !strcmp(v[0].tipo, "series"));
  assert(!strcmp(v[0].titulo, "Frieren"));
  assert(simkl_ler_assistindo("null", v, 12) == 0);
  assert(simkl_ler_assistindo("{}", v, 12) == 0);
  OK("watching: next_to_watch \"S02E03\" vira o episodio seguinte com 0%; anime entra");

  n = simkl_ler_plantowatch(PTW_FILMES, 0, v, 12);
  assert(n == 1 && !strcmp(v[0].imdb, "tt1160419") && v[0].naLista && !strcmp(v[0].tipo, "movie"));
  assert(v[0].poster[0]);   // arte do metahub, sem GET
  n = simkl_ler_plantowatch(PTW_SERIES, 1, v, 12);
  assert(n == 2 && !strcmp(v[0].imdb, "tt2788316") && !strcmp(v[0].tipo, "series"));
  n = simkl_ler_plantowatch(PTW_ANIME, 1, v, 12);
  assert(n == 2 && !strcmp(v[0].imdb, "tt22248376") && !strcmp(v[0].tipo, "series"));
  OK("plantowatch: filmes, series e anime com naLista");
}

static void retomada(void) {
  CatItem v[12];
  int n, i;
  memset(batidas, 0, sizeof batidas);
  n = simkl_continuar(v, 12);
  // 3 pausados + Frieren (anime) + Severance (a seguir). Breaking Bad do
  // watching NAO entra de novo: a serie ja esta pausada no S01E05.
  assert(n == 7);
  int frieren = 0, severance = 0, paused = 0, cyber = 0, shogun = 0;
  for (i = 0; i < n; i++) {
    assert(strncmp(v[i].imdb, "tt0903747:1:6", 13));
    if (i) assert(v[i - 1].retomadoMs >= v[i].retomadoMs);
    frieren += !strcmp(v[i].imdb, "tt22248376:3:4") && !strcmp(v[i].tipo, "series");
    severance += !strcmp(v[i].imdb, "tt11280740:2:3");
    paused += !strcmp(v[i].imdb, "tt1375666");
    cyber += !strcmp(v[i].imdb, "tt12590266:2:1");
    shogun += !strncmp(v[i].imdb, "tt2788316", 9);
  }
  assert(frieren == 1 && severance == 1 && paused == 1);
  // #714: plantowatch COM historico entra no episodio certo (T2E1); SEM
  // historico (Shogun) continua fora da retomada.
  assert(cyber == 1 && shogun == 0);
  assert(simkl_e_a_seguir("tt22248376:3:4"));
  assert(simkl_e_a_seguir("tt11280740:2:3"));
  assert(!simkl_e_a_seguir("tt1375666"));
  // Lists from the library (all-items, one type after the other), playback asked; no
  // status list is downloaded (shows/watching, anime/...).
  assert(batidas[0] == 1 && batidas[1] == 1 && batidas[9] == 1 &&
         batidas[2] == 0 && batidas[8] == 0);
  assert(!semBearer && !comApiKey);
  OK("retomada: pausados + a seguir de shows E anime, sem repetir serie");

  // Atividades iguais: nada de playback nem biblioteca de novo.
  n = simkl_continuar(v, 12);
  assert(n == 7 && batidas[0] == 2 && batidas[1] == 1 && batidas[9] == 1);
  // Atividade nova: a biblioteca e o playback de novo.
  // The fake answers the date_from delta with its whole library (batidas[9]
  // counts it too), whose items have no Simkl ID and repeat across lists:
  // the merge cannot tell them apart, so the library is downloaded again.
  snprintf(atividades, sizeof atividades, "{\"all\":\"2024-01-21T00:00:00Z\"}");
  n = simkl_continuar(v, 12);
  assert(n == 7 && batidas[0] == 3 && batidas[1] == 2 && batidas[10] == 1 && batidas[9] == 3);
  assert(batidas[2] == 0 && batidas[8] == 0);
  OK("retomada: /sync/activities igual nao baixa a biblioteca de novo");

  // Lista cheia: a sugestao nao expulsa nenhum pausado.
  n = simkl_continuar(v, 3);
  assert(n == 3 && !strcmp(v[0].imdb, "tt1375666"));
  for (i = 0; i < n; i++) assert(strcmp(v[i].imdb, "tt11280740:2:3") && strcmp(v[i].imdb, "tt22248376:3:4"));
  assert(!strcmp(v[2].imdb, "tt2560140:2:3"));
  OK("retomada: com a fileira cheia, todos os pausados ficam");
  proximoTeste = 0;
  n = simkl_continuar(v, 12);
  assert(n == 3 && !simkl_e_a_seguir("tt11280740:2:3"));
  proximoTeste = 1;
  OK("retomada: OFF filtra sugestoes antes da disputa");

  // Tirar da retomada: DELETE /sync/playback/<id do registro>.
  n = simkl_continuar(v, 12);
  memset(batidas, 0, sizeof batidas);
  assert(simkl_playback_remover("tt1375666") == 1);
  for (i = 0; i < 200 && !batidas[6]; i++) usleep(10000);
  assert(batidas[6] == 1 && !strcmp(ultimaRota, "/sync/playback/124"));
  assert(simkl_playback_remover("tt9999999") == 0);   // nao veio do Simkl
  OK("tirar da retomada: DELETE /sync/playback/124");
}

static void retomadaDupAlias(void) {
  // Regressao pos-#714 (comentario do PR 1136): o playback de Attack on Titan
  // traz imdb E simkl; o plantowatch traz SO o mesmo simkl — e o mesmo anime.
  // Nao pode entrar duplicado: so o episodio pausado, com o progresso dele.
  static const char *ptwAlias =
    // Watched before the pause (2024-01-14): a later one would make it stale.
    "{\"anime\":[{\"status\":\"plantowatch\",\"last_watched_at\":\"2024-01-13T20:00:00Z\","
    "\"next_to_watch\":\"S02E04\",\"anime\":{\"title\":\"Attack on Titan\","
    "\"ids\":{\"simkl\":98765}}},"
    // Controle: obra DISTINTA so com simkl tem de continuar entrando.
    "{\"status\":\"plantowatch\",\"last_watched_at\":\"2026-10-15T20:00:00Z\","
    "\"next_to_watch\":\"S01E02\",\"anime\":{\"title\":\"Outra Obra\","
    "\"ids\":{\"simkl\":55555}}}]}";
  CatItem v[12];
  int n, i, pausado = 0, dup = 0, outra = 0;
  PTW_ANIME_OVR = ptwAlias;
  memset(batidas, 0, sizeof batidas);
  n = simkl_continuar(v, 12);
  PTW_ANIME_OVR = NULL;
  assert(n > 0 && n <= 12);
  for (i = 0; i < n; i++) {
    if (!strcmp(v[i].imdb, "tt2560140:2:3")) {
      pausado++;
      assert(v[i].progresso == 30); // o progresso real do pause sobrevive
    }
    if (!strncmp(v[i].imdb, "simkl:98765", 11)) dup++;
    if (!strncmp(v[i].imdb, "simkl:55555", 11)) outra++;
  }
  assert(pausado == 1); // uma so entrada para o anime
  assert(dup == 0);     // a sugestao duplicada nao entra
  assert(outra == 1);   // obra distinta so com simkl segue entrando
}

static void retomadaCheia(void) {
  // Achado da revisao: 64 (= SMK_PLAY_MAX) nunca-iniciados VALIDOS na frente nao
  // podem impedir quem tem historico de entrar — com o filtro dentro do
  // parse, eles nao consomem slot nem teto.
  static char grande[64 * 200 + 512];
  CatItem v[12];
  int n, i, profundo = 0, nunca = 0;
  char *w = grande;
  w += sprintf(w, "{\"shows\":[");
  for (i = 0; i < 64; i++) // SMK_PLAY_MAX: teto interno de simkl.c
    w += sprintf(w, "%s{\"status\":\"plantowatch\",\"next_to_watch\":\"S01E01\","
      "\"show\":{\"title\":\"Nunca%d\",\"ids\":{\"imdb\":\"tt77%04d\"}}}",
      i ? "," : "", i, 100 + i);
  sprintf(w, ",{\"status\":\"plantowatch\",\"next_to_watch\":\"S02E01\","
    "\"last_watched_at\":\"2026-10-14T20:00:00Z\","
    "\"show\":{\"title\":\"Profundo\",\"ids\":{\"imdb\":\"tt12590299\"}}}]}");
  PTW_SERIES_OVR = grande;
  memset(batidas, 0, sizeof batidas);
  n = simkl_continuar(v, 12);
  PTW_SERIES_OVR = NULL;
  assert(n > 0 && n <= 12);
  for (i = 0; i < n; i++) {
    profundo += !strcmp(v[i].imdb, "tt12590299:2:1");
    nunca += !strncmp(v[i].imdb, "tt77", 4);
  }
  assert(profundo == 1); // o titulo com historico no fundo da fatia entra
  assert(nunca == 0);    // e nenhum nunca-iniciado vem junto
}

// A new library: the lists of the fixtures as they are now.
static int refazerRetomada(CatItem *v, int max) {
  simkl_esquecer(); free(bibTexto); bibTexto = NULL;
  return simkl_continuar(v, max);
}
static int temCartao(const CatItem *v, int n, const char *id, int progresso) {
  for (int i = 0; i < n; i++) if (!strcmp(v[i].imdb, id) && v[i].progresso == progresso) return 1;
  return 0;
}

// More shows being watched than are read at once, the last one watched at the
// end as a merged library has it: the newest stay, an anime has its place, and
// every card is known as a next episode (the page drops one at 0% that is not).
static void retomadaListaLonga(void) {
  const char *antes = WATCHING, *antesA = WATCHING_ANIME, *antesP = PLAYBACK, *antesF = FEITO_ANIME;
  static const int vendo[] = { 64, 70, 300 };
  static char muitas[50000];
  static CatItem v[40];
  PLAYBACK = "[]";
  FEITO_ANIME = "{\"anime\":[]}";
  WATCHING_ANIME = "{\"anime\":[{\"next_to_watch\":\"S01E05\",\"last_watched_at\":\"2026-01-01T00:00:00Z\","
    "\"show\":{\"title\":\"A\",\"ids\":{\"simkl\":7001,\"imdb\":\"tt7001\"}}}]}";
  for (int c = 0; c < 3; c++) {
    size_t k = (size_t)snprintf(muitas, sizeof muitas, "{\"shows\":[");
    int n, w = 0;
    for (int i = 0; i < vendo[c]; i++)
      k += (size_t)snprintf(muitas + k, sizeof muitas - k, "%s{\"next_to_watch\":\"S01E05\",\"last_watched_at\":\"2025-%02d-%02dT00:00:00Z\","
        "\"show\":{\"title\":\"W\",\"ids\":{\"imdb\":\"tt8%03d\"}}}", i ? "," : "", 1 + i / 28, 1 + i % 28, i);
    snprintf(muitas + k, sizeof muitas - k, "]}");
    WATCHING = muitas;
    n = refazerRetomada(v, 40);
    assert(n == 40 && temCartao(v, n, "tt7001:1:5", 0));
    for (int i = 0; i < n; i++) { w += !strncmp(v[i].imdb, "tt8", 3); assert(simkl_e_a_seguir(v[i].imdb)); }
    assert(w >= 30);
    for (int i = vendo[c] - w; i < vendo[c]; i++) {
      char id[24];
      snprintf(id, sizeof id, "tt8%03d:1:5", i);
      assert(temCartao(v, n, id, 0));
    }
  }
  WATCHING = antes; WATCHING_ANIME = antesA; PLAYBACK = antesP; FEITO_ANIME = antesF;
  simkl_esquecer(); free(bibTexto); bibTexto = NULL;
  OK("long list: the shows just watched stay, and every card is a next episode");
}

// A pause left behind goes, and what follows takes its place; one newer than
// that is someone watching, and stays.
static void retomadaPausaVelha(void) {
#define PAUSA(id, tipo, simkl, n, t, e) "{\"id\":" id ",\"progress\":45,\"paused_at\":\"2026-11-10T10:00:00Z\",\"type\":\"episode\"," \
  "\"episode\":{\"season\":1,\"number\":" n ",\"tvdb_season\":" t ",\"tvdb_number\":" e "},\"" tipo "\":{\"title\":\"P\",\"ids\":{\"simkl\":" simkl ",\"imdb\":\"tt" simkl "\"}}}"
#define ESPECIAL(id, simkl, s, n, t, e) "{\"id\":" id ",\"progress\":45,\"paused_at\":\"2026-11-10T10:00:00Z\",\"type\":\"episode\"," \
  "\"episode\":{\"season\":" s ",\"number\":" n ",\"tvdb_season\":" t ",\"tvdb_number\":" e "},\"anime\":{\"title\":\"P\",\"ids\":{\"simkl\":" simkl ",\"imdb\":\"tt" simkl "\"}}}"
// E3 and the special S0E9 watched `antes`, E7 watched `depois`.
#define VISTOS(antes, depois) "\"seasons\":[{\"number\":0,\"episodes\":[{\"number\":9,\"watched_at\":\"" antes "\"}]}," \
  "{\"number\":1,\"episodes\":[{\"number\":3,\"watched_at\":\"" antes "\"},{\"number\":7,\"watched_at\":\"" depois "\"}]}]"
#define UM3(prox, quando, id, eps) "{\"next_to_watch\":" prox ",\"last_watched_at\":\"" quando "\"," eps ",\"show\":{\"title\":\"P\",\"ids\":{\"simkl\":" id ",\"imdb\":\"tt" id "\"}}}"
#define UM(prox, quando, id) UM3(prox, quando, id, VISTOS("2026-11-08T10:00:00Z", quando))
#define SERIE(prox, quando) "{\"shows\":[" UM(prox, quando, "70") "]}"
#define ANIME(prox, quando) "{\"anime\":[" UM(prox, quando, "71") "]}"
#define VELHO "2026-11-09T10:00:00Z"
#define NOVO "2026-11-20T10:00:00Z"
#define SERIE_ANTES(prox) "{\"shows\":[" UM3(prox, NOVO, "70", VISTOS(NOVO, VELHO)) "]}"
#define ANIME_ANTES(prox) "{\"anime\":[" UM3(prox, NOVO, "71", VISTOS(NOVO, VELHO)) "]}"
// As Simkl sends some titles: the show's block first, with a "seasons" of its own.
#define UM_EXT(prox, id) "{\"show\":{\"title\":\"P\",\"ids\":{\"simkl\":" id ",\"imdb\":\"tt" id "\"},\"ext_ids\":{\"x\":{\"seasons\":[0],\"episodes\":[1]}}}," \
  "\"next_to_watch\":" prox ",\"last_watched_at\":\"" NOVO "\"," VISTOS(VELHO, NOVO) "}"
#define NADA "{\"shows\":[],\"anime\":[]}"
  const char *a = WATCHING, *b = WATCHING_ANIME, *c = FEITO_SERIES, *d = FEITO_ANIME, *h = HOLD, *x = DROPPED, *p = PLAYBACK;
  static CatItem v[16];
  int n;
  static const struct { const char *nome, *assiste, *anime, *feito, *feitoA, *hold, *drop, *ativ; int serie, anim; const char *entra; } casos[] = {
    { "nothing since",       SERIE("\"S01E05\"", "2026-11-09T10:00:00Z"), ANIME("\"E5\"", "2026-11-09T10:00:00Z"), 0, 0, 0, 0, 0, 1, 1, 0 },
    // Watched already, with an episode before it or a special watched since.
    { "earlier one watched", SERIE_ANTES("\"S01E08\""), ANIME_ANTES("\"E8\""), 0, 0, 0, 0, 0, 1, 1, 0 },
    { "earlier, all done",   0, 0, SERIE_ANTES("null"), ANIME_ANTES("null"), 0, 0, 0, 1, 1, 0 },
    { "watched past it",     SERIE("\"S01E08\"", "2026-11-20T10:00:00Z"), ANIME("\"E8\"", "2026-11-20T10:00:00Z"), 0, 0, 0, 0, 0, 0, 0, "tt70:1:8" },
    { "past, ext_ids first", "{\"shows\":[" UM_EXT("\"S01E08\"", "70") "]}", "{\"anime\":[" UM_EXT("\"E8\"", "71") "]}", 0, 0, 0, 0, 0, 0, 0, "tt70:1:8" },
    { "past, then paused",   SERIE("\"S01E08\"", "2026-11-09T10:00:00Z"), ANIME("\"E8\"", "2026-11-09T10:00:00Z"), 0, 0, 0, 0, 0, 1, 1, 0 },
    { "finished",            0, 0, SERIE("null", "2026-11-20T10:00:00Z"), ANIME("null", "2026-11-20T10:00:00Z"), 0, 0, 0, 0, 0, 0 },
    { "watched again",       0, 0, SERIE("null", "2026-11-09T10:00:00Z"), ANIME("null", "2026-11-09T10:00:00Z"), 0, 0, 0, 1, 1, 0 },
    { "on hold",             0, 0, 0, 0, SERIE("\"S01E05\"", "2026-11-09T10:00:00Z"), 0, "{\"all\":\"a\",\"tv_shows\":{\"hold\":\"2026-11-15T10:00:00Z\"}}", 0, 1, 0 },
    { "hold, then paused",   0, 0, 0, 0, SERIE("\"S01E05\"", "2026-11-09T10:00:00Z"), 0, "{\"all\":\"a\",\"tv_shows\":{\"hold\":\"2026-11-09T10:00:00Z\"}}", 1, 1, 0 },
    { "hold, no date",       0, 0, 0, 0, SERIE("\"S01E05\"", "2026-11-09T10:00:00Z"), 0, 0, 0, 1, 0 },
    { "dropped",             0, 0, 0, 0, 0, ANIME("\"E5\"", "2026-11-09T10:00:00Z"), 0, 1, 0, 0 } };
  // The anime's fifth episode is S2E17 on TVDB: its next, "E8", is not before it.
  PLAYBACK = "[" PAUSA("81", "show", "70", "5", "1", "5") "," PAUSA("82", "anime", "71", "5", "2", "17") "]";
  for (size_t i = 0; i < sizeof casos / sizeof *casos; i++) {
    WATCHING = casos[i].assiste ? casos[i].assiste : NADA; WATCHING_ANIME = casos[i].anime ? casos[i].anime : NADA;
    FEITO_SERIES = casos[i].feito ? casos[i].feito : NADA; FEITO_ANIME = casos[i].feitoA ? casos[i].feitoA : NADA;
    HOLD = casos[i].hold ? casos[i].hold : NADA; DROPPED = casos[i].drop ? casos[i].drop : NADA;
    atividadesInteiras = casos[i].ativ;
    n = refazerRetomada(v, 16);
    if (temCartao(v, n, "tt70:1:5", 45) != casos[i].serie || temCartao(v, n, "tt71:2:17", 45) != casos[i].anim ||
        (casos[i].entra && !(temCartao(v, n, casos[i].entra, 0) && simkl_e_a_seguir(casos[i].entra)))) {
      fprintf(stderr, "stale pause: %s\n", casos[i].nome);
      assert(0);
    }
  }
  // A paused special stays whatever regular episode is watched: Simkl has it in
  // season 0 (tt71) or, with only TVDB calling it one, among the others (tt73).
  // tt76 is a special for Simkl alone. On hold they go like the rest.
  PLAYBACK = "[" ESPECIAL("83", "71", "0", "1", "0", "1") "," ESPECIAL("84", "73", "1", "5", "0", "2") ","
    ESPECIAL("85", "76", "0", "1", "2", "1") "]";
  FEITO_SERIES = FEITO_ANIME = HOLD = DROPPED = WATCHING = NADA; atividadesInteiras = NULL;
  WATCHING_ANIME = "{\"anime\":[" UM("\"E8\"", NOVO, "71") "," UM("\"E8\"", NOVO, "73") "," UM("\"E8\"", NOVO, "76") "]}";
  n = refazerRetomada(v, 16);
  assert(temCartao(v, n, "tt71:0:1", 45)); assert(temCartao(v, n, "tt73:0:2", 45)); assert(temCartao(v, n, "tt76:2:1", 45));
  HOLD = WATCHING_ANIME; WATCHING_ANIME = NADA;
  n = refazerRetomada(v, 16);
  assert(!temCartao(v, n, "tt71:0:1", 45) && !temCartao(v, n, "tt73:0:2", 45) && !temCartao(v, n, "tt76:2:1", 45));
  // A special goes once that same one is watched after the pause (tt71 by
  // Simkl's season 0, tt73 by TVDB's, tt70 a regular show's), and not for
  // another one (tt76) or for a regular episode with its number (tt77, tt80). Seen
  // before the pause, it is being watched again (tt78). A special watched, even
  // numbered among the others, ends no regular pause (tt79).
#define EP(n, t, e, quando) "{\"number\":" n ",\"watched_at\":\"" quando "\",\"tvdb\":{\"season\":" t ",\"episode\":" e "}}"
#define VIU(n) "{\"number\":" n ",\"watched_at\":\"" NOVO "\"}"
#define TEMP(t, eps) "{\"number\":" t ",\"episodes\":[" eps "]}"
#define COM(id, temps) UM3("\"E8\"", NOVO, id, "\"seasons\":[" temps "]")
  PLAYBACK = "[" ESPECIAL("83", "71", "0", "1", "0", "1") "," ESPECIAL("84", "73", "1", "5", "0", "2") ","
    PAUSA("85", "show", "70", "3", "0", "3") "," ESPECIAL("86", "76", "0", "1", "0", "1") ","
    ESPECIAL("87", "77", "1", "5", "0", "2") "," ESPECIAL("88", "78", "0", "1", "0", "1") "," PAUSA("89", "anime", "79", "5", "2", "17") ","
    PAUSA("90", "show", "80", "3", "0", "3") "]";
  HOLD = NADA;
  WATCHING = "{\"shows\":[" UM3("\"S01E08\"", NOVO, "70", "\"seasons\":[" TEMP("0", VIU("3")) "]") ","
    UM3("\"S01E08\"", NOVO, "80", "\"seasons\":[" TEMP("1", VIU("3") "," VIU("4")) "]") "]}";
  WATCHING_ANIME = "{\"anime\":[" COM("71", TEMP("0", EP("1", "0", "1", NOVO))) "," COM("73", TEMP("1", EP("5", "0", "2", NOVO))) ","
    COM("76", TEMP("0", EP("2", "0", "2", NOVO)) "," TEMP("1", EP("1", "2", "1", NOVO))) "," COM("77", TEMP("1", EP("5", "2", "5", NOVO))) ","
    COM("78", TEMP("0", EP("1", "0", "1", VELHO))) "," COM("79", TEMP("0", EP("9", "0", "9", NOVO)) "," TEMP("1", EP("7", "0", "4", NOVO))) "]}";
  n = refazerRetomada(v, 16);
  assert(!temCartao(v, n, "tt71:0:1", 45)); assert(!temCartao(v, n, "tt73:0:2", 45)); assert(!temCartao(v, n, "tt70:0:3", 45));
  assert(temCartao(v, n, "tt76:0:1", 45)); assert(temCartao(v, n, "tt77:0:2", 45)); assert(temCartao(v, n, "tt78:0:1", 45));
  assert(temCartao(v, n, "tt79:2:17", 45)); assert(temCartao(v, n, "tt80:0:3", 45));
  // Many at once, in another order than the library: each has its own answer.
  // tt75 is not in the library, and tt74 was dropped.
  PLAYBACK = "[" PAUSA("91", "show", "75", "5", "1", "5") "," PAUSA("92", "anime", "73", "5", "2", "17") ","
    PAUSA("93", "show", "70", "5", "1", "5") "," PAUSA("94", "show", "72", "5", "1", "5") ","
    PAUSA("95", "show", "74", "5", "1", "5") "," PAUSA("96", "anime", "71", "5", "2", "17") ","
    PAUSA("97", "show", "77", "5", "1", "5") "]";
  WATCHING = "{\"shows\":[" UM("\"S01E05\"", "2026-11-09T10:00:00Z", "77") "," UM("\"S01E05\"", "2026-11-09T10:00:00Z", "72") "," UM("\"S01E08\"", "2026-11-20T10:00:00Z", "70") "]}";
  WATCHING_ANIME = "{\"anime\":[" UM("\"E8\"", "2026-11-20T10:00:00Z", "71") "," UM("\"E5\"", "2026-11-09T10:00:00Z", "73") "]}";
  FEITO_SERIES = FEITO_ANIME = HOLD = NADA; DROPPED = "{\"shows\":[" UM("\"S01E05\"", "2026-11-09T10:00:00Z", "74") "]}";
  atividadesInteiras = NULL;
  n = refazerRetomada(v, 16);
  { int pausados = 0;
    for (int i = 0; i < n; i++) pausados += v[i].progresso == 45;
    assert(pausados == 4 && temCartao(v, n, "tt70:1:8", 0) && temCartao(v, n, "tt75:1:5", 45) &&
           temCartao(v, n, "tt73:2:17", 45) && temCartao(v, n, "tt72:1:5", 45) && temCartao(v, n, "tt77:1:5", 45)); }
  // A row's worth of dropped shows first: the paused ones behind them come in,
  // up to the row's size, in the answer's order.
  { static char play[20000], largados[20000];
    size_t k = (size_t)snprintf(play, sizeof play, "["), q = (size_t)snprintf(largados, sizeof largados, "{\"shows\":[");
    for (int i = 0; i < 60; i++) {
      k += (size_t)snprintf(play + k, sizeof play - k, "%s{\"id\":%d,\"progress\":45,\"paused_at\":\"2026-11-10T10:00:00Z\",\"type\":\"episode\","
        "\"episode\":{\"season\":1,\"number\":5},\"show\":{\"title\":\"P\",\"ids\":{\"simkl\":%d,\"imdb\":\"tt6%03d\"}}}", i ? "," : "", 600 + i, 6000 + i, i);
      if (i < 40) q += (size_t)snprintf(largados + q, sizeof largados - q, "%s{\"next_to_watch\":\"S01E05\",\"last_watched_at\":\"" VELHO "\","
        "\"show\":{\"title\":\"P\",\"ids\":{\"simkl\":%d,\"imdb\":\"tt6%03d\"}}}", i ? "," : "", 6000 + i, i);
    }
    snprintf(play + k, sizeof play - k, "]"); snprintf(largados + q, sizeof largados - q, "]}");
    PLAYBACK = play; DROPPED = largados; WATCHING = WATCHING_ANIME = NADA;
    n = refazerRetomada(v, 16);
    assert(n == 16);
    for (int i = 40; i < 56; i++) {
      char id[24];
      snprintf(id, sizeof id, "tt6%03d:1:5", i);
      assert(temCartao(v, n, id, 45));
    }
  }
  WATCHING = a; WATCHING_ANIME = b; FEITO_SERIES = c; FEITO_ANIME = d; HOLD = h; DROPPED = x; PLAYBACK = p;
  simkl_esquecer(); free(bibTexto); bibTexto = NULL;
  OK("a pause left behind goes; one newer than the library stays");
}

// One show, one Simkl entry per season, one IMDb ID: Kaiju No. 8. A pause in the
// first (S1E10) goes once a later episode is watched in another entry.
static void retomadaTemporadas(void) {
#define TEMPORADA(simkl, mapa, prox, quando, eps) "{\"status\":\"watching\",\"mapped_tvdb_seasons\":[" mapa "],\"next_to_watch\":" prox \
  ",\"last_watched_at\":\"" quando "\",\"show\":{\"title\":\"K\",\"ids\":{\"simkl\":" simkl ",\"imdb\":\"tt90\"}},\"seasons\":[" eps "]}"
#define S1 TEMPORADA("90", "1", "\"E10\"", VELHO, TEMP("1", EP("9", "1", "9", VELHO)))
  const char *a = WATCHING, *b = WATCHING_ANIME, *c = FEITO_SERIES, *d = FEITO_ANIME, *h = HOLD, *x = DROPPED, *p = PLAYBACK;
  static CatItem v[16];
  static const struct { const char *nome, *anime; int pausa; const char *entra; } casos[] = {
    { "season 2 watched since", S1 "," TEMPORADA("91", "2", "\"E2\"", NOVO, TEMP("1", EP("1", "2", "1", NOVO))), 0, "tt90:2:2" },
    { "season 2 comes first",   TEMPORADA("91", "2", "\"E2\"", NOVO, TEMP("1", EP("1", "2", "1", NOVO))) "," S1, 0, "tt90:2:2" },
    // The season's second part counts from 1 again.
    { "season 2, part 2",       S1 "," TEMPORADA("91", "2", "\"E2\"", NOVO, TEMP("1", EP("1", "2", "13", NOVO))), 0, "tt90:2:14" },
    { "seasons 2 and 3",        S1 "," TEMPORADA("91", "2", "\"E13\"", VELHO, TEMP("1", EP("12", "2", "12", VELHO))) ","
      TEMPORADA("92", "3", "\"E2\"", NOVO, TEMP("1", EP("1", "3", "1", NOVO))), 0, "tt90:3:2" },
    { "the first's part 2",     S1 "," TEMPORADA("91", "1", "null", NOVO, TEMP("1", EP("1", "1", "13", NOVO))), 0, 0 },
    { "season 2 before it",     S1 "," TEMPORADA("91", "2", "\"E2\"", VELHO, TEMP("1", EP("1", "2", "1", VELHO))), 1, 0 },
    { "an earlier episode",     S1 "," TEMPORADA("91", "1", "\"E2\"", NOVO, TEMP("1", EP("1", "1", "3", NOVO))), 1, 0 },
    { "a special, by TVDB",     S1 "," TEMPORADA("91", "2", "\"E2\"", NOVO, TEMP("1", EP("1", "0", "3", NOVO))), 1, 0 },
    { "a special, by Simkl",    S1 "," TEMPORADA("91", "2", "\"E2\"", NOVO, TEMP("0", EP("1", "2", "3", NOVO))), 1, 0 },
    { "without TVDB's numbers", S1 "," TEMPORADA("91", "2", "\"E12\"", NOVO, TEMP("1", VIU("11"))), 1, 0 } };
  FEITO_SERIES = FEITO_ANIME = HOLD = DROPPED = WATCHING = NADA; atividadesInteiras = NULL;
  for (size_t i = 0; i < sizeof casos / sizeof *casos; i++) {
    char lib[2000];
    snprintf(lib, sizeof lib, "{\"anime\":[%s]}", casos[i].anime);
    WATCHING_ANIME = lib;
    PLAYBACK = "[" PAUSA("81", "anime", "90", "10", "1", "10") "]";
    int n = refazerRetomada(v, 16), nela = 0;
    for (int j = 0; j < n; j++) nela += !strncmp(v[j].imdb, "tt90", 4);
    if (temCartao(v, n, "tt90:1:10", 45) != casos[i].pausa || nela != 1 ||
        (casos[i].entra && !(temCartao(v, n, casos[i].entra, 0) && simkl_e_a_seguir(casos[i].entra)))) {
      fprintf(stderr, "seasons apart: %s\n", casos[i].nome);
      assert(0);
    }
    // A paused special asks for itself only.
    PLAYBACK = "[" ESPECIAL("82", "90", "0", "1", "0", "1") "," ESPECIAL("83", "90", "0", "2", "1", "11") "]";
    n = refazerRetomada(v, 16);
    assert(temCartao(v, n, "tt90:0:1", 45)); assert(temCartao(v, n, "tt90:1:11", 45));
  }
  // Both seasons in watching and nothing watched in the second: the card stays
  // with the first, whichever Simkl lists first.
#define S2_NADA "{\"status\":\"watching\",\"mapped_tvdb_seasons\":[2],\"next_to_watch\":\"E1\",\"last_watched_at\":null," \
  "\"show\":{\"title\":\"K Season 2\",\"ids\":{\"simkl\":91,\"imdb\":\"tt90\"}}}"
  PLAYBACK = "[]";
  for (int i = 0; i < 2; i++) {
    WATCHING_ANIME = i ? "{\"anime\":[" S2_NADA "," S1 "]}" : "{\"anime\":[" S1 "," S2_NADA "]}";
    int n = refazerRetomada(v, 16);
    int nela = 0;
    for (int j = 0; j < n; j++) if (!strncmp(v[j].imdb, "tt90", 4)) { nela++; assert(!strcmp(v[j].titulo, "K")); }
    assert(nela == 1); assert(temCartao(v, n, "tt90:1:10", 0));
  }
  // No IMDb id: no list to ask, so TVDB's number.
  WATCHING_ANIME = "{\"anime\":[{\"status\":\"watching\",\"mapped_tvdb_seasons\":[2],\"next_to_watch\":\"E2\",\"last_watched_at\":\"" NOVO "\","
    "\"show\":{\"title\":\"K\",\"ids\":{\"simkl\":95,\"tmdb\":777}},\"seasons\":[" TEMP("1", EP("1", "2", "13", NOVO)) "]}]}";
  { int n = refazerRetomada(v, 16); assert(temCartao(v, n, "tmdb:777:2:14", 0)); }
  WATCHING = a; WATCHING_ANIME = b; FEITO_SERIES = c; FEITO_ANIME = d; HOLD = h; DROPPED = x; PLAYBACK = p;
  simkl_esquecer(); free(bibTexto); bibTexto = NULL;
  OK("one entry per season: a pause goes for a later season, and the one watched last has the card");
}

static void maisMenos(void) {
  char corpo[200];
  CatItem v[12];
  // Os corpos, exatamente como a doc do add-to-list e do history/remove.
  assert(simkl_corpo_lista(corpo, sizeof corpo, "tt1375666", "movie", 1));
  assert(!strcmp(corpo, "{\"movies\":[{\"to\":\"plantowatch\",\"ids\":{\"imdb\":\"tt1375666\"}}]}"));
  assert(simkl_corpo_lista(corpo, sizeof corpo, "tt0903747:1:5", "series", 1));
  assert(!strcmp(corpo, "{\"shows\":[{\"to\":\"plantowatch\",\"ids\":{\"imdb\":\"tt0903747\"}}]}"));
  assert(simkl_corpo_lista(corpo, sizeof corpo, "tt0903747", "series", 0));
  assert(!strcmp(corpo, "{\"shows\":[{\"ids\":{\"imdb\":\"tt0903747\"}}]}"));
  assert(!simkl_corpo_lista(corpo, sizeof corpo, "kitsu:123", "series", 1));
  assert(!simkl_corpo_lista(corpo, sizeof corpo, "tt12\"}]", "movie", 1));
  assert(!strcmp(simkl_rota_lista(1), "/sync/add-to-list"));
  assert(!strcmp(simkl_rota_lista(0), "/sync/history/remove"));
  OK("+ e -: corpo e rota do Simkl");

  // O "+" de verdade, pelo fio.
  memset(batidas, 0, sizeof batidas);
  assert(simkl_lista_tipo("tt1375666", "movie", 1) == 1);
  assert(esperarEscrita() == SMK_OP_CONFIRMADA);
  assert(batidas[5] == 1 && !strcmp(ultimaRota, "/sync/add-to-list"));
  assert(!strcmp(ultimoCorpo, "{\"movies\":[{\"to\":\"plantowatch\",\"ids\":{\"imdb\":\"tt1375666\"}}]}"));
  assert(simkl_na_plantowatch("tt1375666"));
  // E o "-" do que o "+" acabou de por.
  assert(simkl_lista_tipo("tt1375666", "movie", 0) == 1);
  assert(esperarEscrita() == SMK_OP_CONFIRMADA);
  assert(batidas[5] == 2 && !strcmp(ultimaRota, "/sync/history/remove"));
  assert(!strcmp(ultimoCorpo, "{\"movies\":[{\"ids\":{\"imdb\":\"tt1375666\"}}]}"));
  assert(!simkl_na_plantowatch("tt1375666"));
  // "-" num titulo FORA do Plan to Watch conhecido: nada sai.
  assert(simkl_lista_tipo("tt0903747", "series", 0) == 0);
  assert(batidas[5] == 2);
  OK("+ poe no Plan to Watch; - so tira o que esta la (history/remove apagaria o historico)");

  // O Plan to Watch lido da rede alimenta a guarda do "-".
  memset(batidas, 0, sizeof batidas);
  // Dune + Shogun + Repetido + Cyberpunk. Frieren (anime) tem o MESMO imdb de
  // Repetido: baixado, mas entra uma vez so.
  assert(simkl_plantowatch(v, 12) == 4);
  // From the library: no movies/shows/anime plantowatch request.
  assert(batidas[3] == 0 && batidas[4] == 0 && batidas[8] == 0);
  assert(v[0].naLista && v[1].naLista && v[2].naLista);
  assert(!strcmp(v[2].imdb, "tt22248376") && !strcmp(v[2].tipo, "series"));
  assert(simkl_na_plantowatch("tt2788316") && simkl_na_plantowatch("tt1160419"));
  assert(simkl_na_plantowatch("tt22248376"));
  assert(simkl_plantowatch_pronto());
  assert(simkl_lista_tipo("tt2788316", "series", 0) == 1);
  assert(esperarEscrita() == SMK_OP_CONFIRMADA);
  assert(!strcmp(ultimoCorpo, "{\"shows\":[{\"ids\":{\"imdb\":\"tt2788316\"}}]}"));
  OK("plantowatch da rede: naLista e a guarda do - conhece o que veio de la");
  // No library (download failed, nothing saved): no list, not an empty one.
  bibEsperar();
  simkl_esquecer();
  assert(!simkl_plantowatch_pronto());
  free(bibTexto); bibTexto = NULL;
  libraryFailure = 1;
  assert(simkl_plantowatch(v, 12) == -1);
  libraryFailure = 0;
  bibEsperar();
  simkl_esquecer();
  OK("partial Simkl library is rejected instead of replacing complete membership");
}

static void perfilRedeCasos(void) {
  PerfilDados d;
  // No library (its download fails): the month is asked from Simkl.
  bibEsperar();
  simkl_esquecer();
  free(bibTexto); bibTexto = NULL;
  libraryFailure = 1;
  perfilRede = 1;
  assert(simkl_perfil(&d) && !strcmp(d.nome, "Identidade Simkl"));
  perfilHistorySt = 500;
  assert(!simkl_perfil(&d));
  perfilHistorySt = 200; perfilHistoryBody = "<html>erro</html>";
  assert(!simkl_perfil(&d));
  perfilHistoryBody = "{}";
  semBearer = 0; trocarNaResposta = 1;
  assert(!simkl_perfil(&d));
  assert(!semBearer);  // os dois pedidos usam a mesma credencial capturada
  tokenAtual = TOKEN; credGeracao++; trocarNaResposta = 2;
  assert(!simkl_perfil(&d));
  tokenAtual = TOKEN; credGeracao++; trocarNaResposta = 0; perfilRede = 0;
  libraryFailure = 0;
  bibEsperar();
  simkl_esquecer();
  OK("perfil: HTTP/HTML falham e relink no meio da consulta nao mistura contas");
}

static const char *ativDelta(const char *all, const char *playback, const char *watching,
                             const char *removidoFilmes);
// With a library: the month's plays come from it (no month request), and the
// name only when Simkl's settings activity moved.
static void perfilBiblioteca(void) {
  PerfilDados d;
  char agora[32], lib[2000], ativ[300];
  time_t t = time(NULL);
  int settingsAntes, mesAntes;
  strftime(agora, sizeof agora, "%Y-%m-%dT%H:%M:%SZ", gmtime(&t));
  snprintf(lib, sizeof lib,
           "{\"shows\":[{\"status\":\"watching\",\"show\":{\"title\":\"Show B\",\"runtime\":40,"
           "\"ids\":{\"simkl\":2,\"imdb\":\"tt0000002\"}},\"seasons\":[{\"number\":1,\"episodes\":["
           "{\"number\":1,\"watched_at\":\"2020-01-01T00:00:00Z\"},"
           "{\"number\":2,\"watched_at\":\"%s\"},{\"number\":3,\"watched_at\":\"%s\"}]}]}],"
           "\"anime\":[{\"status\":\"watching\",\"mapped_tvdb_seasons\":[2],"
           "\"show\":{\"title\":\"Kaiju S2\",\"ids\":{\"simkl\":6,\"imdb\":\"tt0000006\"}},"
           "\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":8,\"watched_at\":\"%s\","
           "\"tvdb\":{\"season\":2,\"episode\":8}}]}]},"
           "{\"status\":\"watching\",\"mapped_tvdb_seasons\":[1,2,22],"
           "\"show\":{\"title\":\"Long Anime\",\"ids\":{\"simkl\":7,\"imdb\":\"tt0000007\"}},"
           "\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1122,\"watched_at\":\"%s\","
           "\"tvdb\":{\"season\":22,\"episode\":37}}]}]}],"
           "\"movies\":[{\"status\":\"completed\",\"last_watched_at\":\"%s\","
           "\"movie\":{\"title\":\"Movie A\",\"runtime\":100,\"ids\":{\"simkl\":3,\"imdb\":\"tt0000003\"}}}]}",
           agora, agora, agora, agora, agora);
  bibEsperar();
  simkl_esquecer();
  free(bibTexto); bibTexto = NULL;
  memset(batidas, 0, sizeof batidas);
  historicoCorpo = lib;
  snprintf(ativ, sizeof ativ, "%s", ativDelta("2026-11-01T00:00:00Z", "2026-11-01T00:00:00Z",
                                              "2026-11-01T00:00:00Z", NULL));
  atividadesInteiras = ativ;
  perfilRede = 1;
  settingsAntes = pedidosSettings; mesAntes = pedidosMesPerfil;
  assert(simkl_perfil(&d) && !strcmp(d.nome, "Identidade Simkl"));
  // Two show episodes this month (not the 2020 one), two anime episodes and
  // the movie; no month request.
  assert(d.episodios == 4 && d.filmes == 1 && d.plays == 5 && d.minutos == 180);
  // Anime labels: a per-season entry by its TVDB placement, one numbered
  // across the show by Simkl's number (not "T1E8" / "T1E1122").
  { int kaiju = 0, longo = 0;
    for (int i = 0; i < d.nDestaques; i++) {
      if (!strcmp(d.destaques[i].id, "tt0000006")) kaiju = !strcmp(d.destaques[i].detalhe, "T2E8");
      if (!strcmp(d.destaques[i].id, "tt0000007")) longo = !strcmp(d.destaques[i].detalhe, "E1122");
    }
    assert(kaiju && longo); }
  assert(pedidosMesPerfil == mesAntes && pedidosSettings == settingsAntes + 1);
  // Opened again, settings activity the same: the name is kept.
  assert(simkl_perfil(&d) && !strcmp(d.nome, "Identidade Simkl"));
  assert(pedidosSettings == settingsAntes + 1 && pedidosMesPerfil == mesAntes);
  // The settings moved (name or avatar changed on Simkl; "all" moves with
  // them, as on Simkl): asked again.
  snprintf(ativ, sizeof ativ, "%s", ativDelta("2026-11-02T00:00:00Z", "2026-11-01T00:00:00Z",
                                              "2026-11-01T00:00:00Z", NULL));
  { char *m = strstr(ativ, "\"settings\":{\"all\":\"2026-01-01");
    assert(m);
    memcpy(m + 19, "2027", 4); }
  assert(simkl_perfil(&d) && pedidosSettings == settingsAntes + 2);
  assert(pedidosMesPerfil == mesAntes);
  perfilRede = 0;
  bibEsperar();
  historicoCorpo = atividadesInteiras = NULL;
  simkl_esquecer();
  free(bibTexto); bibTexto = NULL;
  OK("perfil: the month from the library, the name only when its settings moved");
}

static void bibEsperar(void) {
  for (int i = 0; i < 2000 && simkl_biblioteca_carregando(); i++) usleep(1000);
  assert(!simkl_biblioteca_carregando());
}
// The whole pull saves the library: activities asked first, the pages as one
// all-items body, signed by the link. Read back, it imports the same marks.
// Step 1c: the library loads in the background when the profile opens; the
// list readers share it from memory.
static void bibliotecaNaAbertura(void) {
  char *r;
  int ativ, puxadas, gravadas;
  bibEsperar();
  simkl_esquecer();
  tokenAtual = TOKEN;
  free(bibTexto); bibTexto = NULL; bibGravacoes = 0;

  // No saved copy: activities, the whole library, saved — never the token.
  ativ = batidas[0]; puxadas = batidas[9];
  simkl_biblioteca_iniciar();
  bibEsperar();
  assert(batidas[0] == ativ + 1 && batidas[9] == puxadas + 1 && bibGravacoes == 1);
  assert(bibTexto && !strstr(bibTexto, TOKEN));
  assert(!strcmp(bibNome, "simkl-biblioteca-p2.txt"));
  OK("open: no saved copy downloads and saves the library, never the token");

  // The readers share it: with SMK_BIB_FRESCA 0 (as compiled here) a read
  // checks with Simkl once; unchanged activities keep the library in memory.
  ativ = batidas[0];
  r = simkl_lista_corpo("shows", "watching");
  bibEsperar();
  assert(r && strstr(r, "Severance") && !strstr(r, "\"seasons\""));
  free(r);
  assert(batidas[0] == ativ + 1 && batidas[9] == puxadas + 1);
  OK("open: the status lists are read from memory, one activities check");

  // Next launch, nothing changed on Simkl: the saved copy, one activities
  // request, no download, no save.
  bibEsperar();
  simkl_esquecer();
  ativ = batidas[0]; puxadas = batidas[9]; gravadas = bibGravacoes;
  simkl_biblioteca_iniciar();
  bibEsperar();
  assert(batidas[0] == ativ + 1 && batidas[9] == puxadas && bibGravacoes == gravadas);
  OK("open: activities unchanged uses the saved copy, downloads nothing");

  // Something changed: a delta, then (the fake's items repeat across lists
  // and carry no Simkl ID — unmergeable) the whole library, saved.
  bibEsperar();
  simkl_esquecer();
  snprintf(atividades, sizeof atividades, "{\"all\":\"2024-01-22T00:00:00Z\"}");
  ativ = batidas[0]; puxadas = batidas[9];
  { int deltasAntes = batidas[10];
    simkl_biblioteca_iniciar();
    bibEsperar();
    assert(batidas[0] == ativ + 1 && batidas[10] == deltasAntes + 1 &&
           batidas[9] == puxadas + 2 && bibGravacoes == gravadas + 1);
    assert(strstr(bibTexto, "2024-01-22T00:00:00Z")); }
  OK("open: activities moved downloads and saves again");

  // A reader waits for a load already on its way instead of starting one.
  bibEsperar();
  simkl_esquecer();
  puxadas = batidas[9];
  simkl_biblioteca_iniciar();
  r = simkl_lista_corpo("shows", "watching");
  bibEsperar();
  assert(r && batidas[9] == puxadas);
  free(r);
  OK("open: a reader waits for the load in progress, no second one");

  // No link: nothing starts.
  bibEsperar();
  simkl_esquecer();
  tokenAtual = "";
  ativ = batidas[0];
  simkl_biblioteca_iniciar();
  assert(!simkl_biblioteca_carregando() && batidas[0] == ativ);
  tokenAtual = TOKEN;
  OK("open: no Simkl link starts nothing");
}

// STEP 2: the library brought up to date by what moved in the activities.
// Every item has a Simkl ID, as on Simkl.
static const char *DELTA_L0 =
  "{\"shows\":[{\"status\":\"watching\",\"next_to_watch\":\"S01E03\","
  "\"show\":{\"title\":\"Show B\",\"ids\":{\"simkl\":2,\"imdb\":\"tt0000002\"}},"
  "\"seasons\":[{\"number\":1,\"episodes\":["
  "{\"number\":1,\"watched_at\":\"2026-10-01T00:00:00Z\"},"
  "{\"number\":2,\"watched_at\":\"2026-10-02T00:00:00Z\"}]}]}],"
  "\"anime\":[],"
  "\"movies\":[{\"status\":\"plantowatch\",\"movie\":{\"title\":\"Movie A\","
  "\"ids\":{\"simkl\":3,\"imdb\":\"tt0000003\"}}}]}";
// Show B finished (episode 3) and Show C started.
static const char *DELTA_D1 =
  "{\"shows\":[{\"status\":\"completed\",\"next_to_watch\":null,"
  "\"show\":{\"title\":\"Show B\",\"ids\":{\"simkl\":2,\"imdb\":\"tt0000002\"}},"
  "\"seasons\":[{\"number\":1,\"episodes\":["
  "{\"number\":1,\"watched_at\":\"2026-10-01T00:00:00Z\"},"
  "{\"number\":2,\"watched_at\":\"2026-10-02T00:00:00Z\"},"
  "{\"number\":3,\"watched_at\":\"2026-11-02T00:00:00Z\"}]}]},"
  "{\"status\":\"watching\",\"next_to_watch\":\"S01E02\","
  "\"show\":{\"title\":\"Show C\",\"ids\":{\"simkl\":4,\"imdb\":\"tt0000004\"}}}]}";
static char deltaAtiv[600];
static const char *ativDelta(const char *all, const char *playback, const char *watching,
                             const char *removidoFilmes) {
  snprintf(deltaAtiv, sizeof deltaAtiv,
           "{\"all\":\"%s\",\"settings\":{\"all\":\"2026-01-01T00:00:00Z\"},"
           "\"tv_shows\":{\"all\":\"%s\",\"rated_at\":null,\"playback\":\"%s\","
           "\"plantowatch\":null,\"watching\":\"%s\",\"completed\":\"%s\",\"hold\":null,"
           "\"dropped\":null,\"removed_from_list\":null},"
           "\"anime\":{\"all\":null,\"playback\":null,\"watching\":null,\"removed_from_list\":null},"
           "\"movies\":{\"all\":\"%s\",\"playback\":null,\"plantowatch\":\"2026-10-01T00:00:00Z\","
           "\"completed\":null,\"removed_from_list\":%s%s%s}}",
           all, all, playback, watching, watching, all,
           removidoFilmes ? "\"" : "", removidoFilmes ? removidoFilmes : "null",
           removidoFilmes ? "\"" : "");
  return deltaAtiv;
}
static int contar(const char *s, const char *t) {
  int n = 0;
  for (const char *p = s; p && (p = strstr(p, t)); p += strlen(t)) n++;
  return n;
}
// A list read: with SMK_BIB_FRESCA 0 here, each one checks with Simkl.
static char *listaDelta(const char *tipo, const char *estado) {
  char *r = simkl_lista_corpo(tipo, estado);
  bibEsperar();
  return r;
}

static void bibliotecaDelta(void) {
  char *r;
  int puxadas, deltas, grav;
  bibEsperar();
  simkl_esquecer();
  tokenAtual = TOKEN;
  free(bibTexto); bibTexto = NULL;
  memset(batidas, 0, sizeof batidas);
  historicoCorpo = DELTA_L0;
  atividadesInteiras = ativDelta("2026-11-01T00:00:00Z", "2026-11-01T00:00:00Z",
                                 "2026-11-01T00:00:00Z", NULL);
  simkl_biblioteca_iniciar();
  bibEsperar();
  assert(batidas[9] == 1 && batidas[10] == 0 && bibGravacoes > 0);
  grav = bibGravacoes;

  // Only playback moved: nothing to download, nothing saved. Not on the next
  // launch either (the saved copy's buckets are the same).
  atividadesInteiras = ativDelta("2026-11-01T01:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-01T00:00:00Z", NULL);
  r = listaDelta("shows", "watching");
  assert(r && strstr(r, "Show B"));
  free(r);
  assert(batidas[9] == 1 && batidas[10] == 0 && batidas[11] == 0 && bibGravacoes == grav);
  simkl_esquecer();
  simkl_biblioteca_iniciar();
  bibEsperar();
  assert(batidas[9] == 1 && batidas[10] == 0 && batidas[11] == 0 && bibGravacoes == grav);
  OK("delta: only playback moved downloads nothing, at once or on the next launch");

  // A status bucket moved: one date_from request from the last activities;
  // Show B replaced (completed, 3 episodes), Show C added, saved.
  historicoDelta = DELTA_D1;
  atividadesInteiras = ativDelta("2026-11-02T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-02T00:00:00Z", NULL);
  r = listaDelta("shows", "watching");
  assert(batidas[9] == 1 && batidas[10] == 1 && batidas[11] == 0);
  // From the activities last confirmed: the playback-only check moved them on.
  assert(!strcmp(ultimoDesde, "2026-11-01T01:00:00Z"));
  assert(r && strstr(r, "Show C") && !strstr(r, "Show B"));
  free(r);
  r = listaDelta("shows", "completed");
  assert(r && contar(r, "Show B") == 1);
  free(r);
  assert(bibGravacoes == grav + 1 && strstr(bibTexto, "Show C") &&
         strstr(bibTexto, "2026-11-02T00:00:00Z") && contar(bibTexto, "\"simkl\":2,") == 1);
  OK("delta: a moved bucket asks date_from once, replaces by Simkl ID, adds, saves");

  // Only removed_from_list moved: the IDs-only list, no delta; Movie A goes.
  historicoSoIds = "{\"shows\":[{\"show\":{\"ids\":{\"simkl\":2}}},"
                 "{\"show\":{\"ids\":{\"simkl\":4}}}],\"anime\":[],\"movies\":[]}";
  atividadesInteiras = ativDelta("2026-11-03T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-02T00:00:00Z", "2026-11-03T00:00:00Z");
  r = listaDelta("movies", "plantowatch");
  assert(batidas[10] == 1 && batidas[11] == 1);
  assert(r && !strstr(r, "Movie A"));
  free(r);
  assert(bibGravacoes == grav + 2 && !strstr(bibTexto, "Movie A") && strstr(bibTexto, "Show C"));
  OK("delta: removed_from_list asks the IDs-only list and drops what is gone");

  // The delta fails: the library stays, nothing saved, the next read retries.
  atividadesInteiras = ativDelta("2026-11-04T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-04T00:00:00Z", "2026-11-03T00:00:00Z");
  deltaFalha = 1;
  deltas = batidas[10];
  r = listaDelta("shows", "watching");
  assert(r && strstr(r, "Show C"));
  free(r);
  assert(batidas[10] == deltas + 1 && bibGravacoes == grav + 2);
  deltaFalha = 0;
  r = listaDelta("shows", "watching");
  free(r);
  assert(batidas[10] == deltas + 2 && bibGravacoes == grav + 3);
  assert(!strcmp(ultimoDesde, "2026-11-03T00:00:00Z"));
  OK("delta: a failed delta keeps the library and asks again on the next read");

  // A delta over Simkl's max_items: asking it again would get the same 400,
  // so the whole library comes instead (type by type) and is saved.
  atividadesInteiras = ativDelta("2026-11-04T12:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-04T12:00:00Z", "2026-11-03T00:00:00Z");
  deltaGrande = 1;
  deltas = batidas[10]; puxadas = batidas[9]; grav = bibGravacoes;
  r = listaDelta("shows", "watching");
  free(r);
  assert(batidas[10] == deltas + 1 && batidas[9] == puxadas + 1 && bibGravacoes == grav + 1);
  deltaGrande = 0;
  OK("delta: one over max_items downloads the whole library instead");

  // Items without a Simkl ID (Simkl always sends one) still go by delta. A new
  // one is added; the two Kaiju seasons share an IMDb ID, not a MAL ID.
  historicoDelta = "{\"shows\":[{\"status\":\"watching\",\"show\":{\"title\":\"No ID\","
                   "\"ids\":{\"imdb\":\"tt0000009\"}}}],"
                   "\"anime\":[{\"status\":\"watching\",\"show\":{\"title\":\"Kaiju S1\","
                   "\"ids\":{\"simkl\":5,\"imdb\":\"tt0000008\",\"mal\":\"1\"}}},"
                   "{\"status\":\"watching\",\"show\":{\"title\":\"Kaiju S2\","
                   "\"ids\":{\"simkl\":6,\"imdb\":\"tt0000008\",\"mal\":\"2\"}}}]}";
  atividadesInteiras = ativDelta("2026-11-05T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-05T00:00:00Z", "2026-11-03T00:00:00Z");
  puxadas = batidas[9]; deltas = batidas[10];
  r = listaDelta("shows", "watching");
  free(r);
  assert(batidas[10] == deltas + 1 && batidas[9] == puxadas);
  assert(contar(bibTexto, "No ID") == 1 && strstr(bibTexto, "Kaiju S2"));
  // Without a Simkl ID, its IMDb and MAL IDs pick season 2 alone.
  historicoDelta = "{\"anime\":[{\"status\":\"completed\",\"show\":{\"title\":\"Kaiju S2 done\","
                   "\"ids\":{\"imdb\":\"tt0000008\",\"mal\":2}}}]}";
  atividadesInteiras = ativDelta("2026-11-06T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-06T00:00:00Z", "2026-11-03T00:00:00Z");
  r = listaDelta("shows", "watching");
  free(r);
  assert(batidas[10] == deltas + 2 && batidas[9] == puxadas);
  assert(strstr(bibTexto, "Kaiju S1\"") && strstr(bibTexto, "Kaiju S2 done") &&
         !strstr(bibTexto, "Kaiju S2\""));
  OK("delta: items without a Simkl ID are added or matched by their other IDs");

  // Only the IMDb ID: both seasons fit, so the whole library instead.
  historicoDelta = "{\"anime\":[{\"status\":\"completed\",\"show\":{\"title\":\"Kaiju ?\","
                   "\"ids\":{\"imdb\":\"tt0000008\"}}}]}";
  atividadesInteiras = ativDelta("2026-11-07T00:00:00Z", "2026-11-01T01:00:00Z",
                                 "2026-11-07T00:00:00Z", "2026-11-03T00:00:00Z");
  r = listaDelta("shows", "watching");
  free(r);
  assert(batidas[10] == deltas + 3 && batidas[9] == puxadas + 1);
  assert(!strstr(bibTexto, "Kaiju") && strstr(bibTexto, "Movie A"));   // DELTA_L0 again
  OK("delta: an item without a Simkl ID that fits several downloads the whole library");

  // Continue watching asks /sync/playback only when the playback timestamps
  // move: watching an episode or changing a list moves "all", not them.
  { CatItem v[12];
    int play;
    historicoDelta = "{\"shows\":[]}";
    atividadesInteiras = ativDelta("2026-11-08T00:00:00Z", "2026-11-08T00:00:00Z",
                                   "2026-11-07T00:00:00Z", "2026-11-03T00:00:00Z");
    play = batidas[1];
    simkl_continuar(v, 12);
    bibEsperar();
    assert(batidas[1] == play + 1);
    atividadesInteiras = ativDelta("2026-11-09T00:00:00Z", "2026-11-08T00:00:00Z",
                                   "2026-11-09T00:00:00Z", "2026-11-03T00:00:00Z");
    simkl_continuar(v, 12);
    bibEsperar();
    assert(batidas[1] == play + 1);
    atividadesInteiras = ativDelta("2026-11-10T00:00:00Z", "2026-11-10T00:00:00Z",
                                   "2026-11-09T00:00:00Z", "2026-11-03T00:00:00Z");
    simkl_continuar(v, 12);
    bibEsperar();
    assert(batidas[1] == play + 2); }
  OK("playback: asked again only when its own timestamps move");

  bibEsperar();
  historicoCorpo = historicoDelta = historicoSoIds = atividadesInteiras = NULL;
  simkl_esquecer();
  free(bibTexto); bibTexto = NULL;
}

static void perfilFalhas(void) {
  PerfilDados d;
  time_t agora = (time_t)(js_ms_iso("2026-10-12T12:00:00Z") / 1000);
  assert(!simkl_perfil_ler("{\"user\":{\"name\":\"Pessoa\"}}", NULL, &d, agora));
  assert(!simkl_perfil_ler(NULL, "<html>erro</html>", &d, agora));
  assert(!simkl_perfil_ler(NULL, "{\"error\":\"unauthorized\"}", &d, agora));
  assert(!simkl_perfil_ler(NULL, "{\"movies\":[", &d, agora));
  assert(!simkl_perfil_ler(NULL, "{\"movies\":null}", &d, agora));
  assert(simkl_perfil_ler(NULL, "{\"movies\":[],\"shows\":[],\"anime\":[]}", &d, agora));
  assert(d.plays == 0 && d.nDestaques == 0);
  assert(simkl_perfil_ler(NULL, "{}", &d, agora));
  OK("perfil: falha de historico nao vira zero reproducoes; vazio confirmado e aceito");
}

static void perfilAnimeRanking(void) {
  const char *itens =
    "{\"movies\":["
    "{\"last_watched_at\":\"2026-10-10T12:00:00Z\",\"movie\":{\"ids\":{\"imdb\":\"tt1\"}}},"
    "{\"last_watched_at\":\"2026-10-10T12:00:00Z\",\"movie\":{\"ids\":{\"imdb\":\"tt2\"}}},"
    "{\"last_watched_at\":\"2026-10-10T12:00:00Z\",\"movie\":{\"ids\":{\"imdb\":\"tt3\"}}},"
    "{\"last_watched_at\":\"2026-10-10T12:00:00Z\",\"movie\":{\"ids\":{\"imdb\":\"tt4\"}}}],"
    "\"anime\":[{\"anime\":{\"title\":\"Anime\",\"runtime\":24,\"ids\":{\"imdb\":\"tt5\"}},"
    "\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"2026-10-11T12:00:00Z\"},"
    "{\"number\":2,\"watched_at\":\"2026-10-12T12:00:00Z\"}]}]}]}";
  PerfilDados d;
  time_t agora = (time_t)(js_ms_iso("2026-10-12T15:00:00Z") / 1000);
  assert(simkl_perfil_ler(NULL, itens, &d, agora));
  assert(d.plays == 6 && d.filmes == 4 && d.episodios == 2 && d.minutos == 48);
  assert(d.nDestaques == 4 && !strcmp(d.destaques[0].id, "tt5"));
  assert(d.destaques[0].plays == 2 && d.destaques[0].minutos == 48);
  assert(d.streakAtual == 3 && d.diasAtivosMes == 3 && d.atividade[11] == 1);
  assert(d.nGeneros == 0 && d.parcial && !d.anoCompleto && !d.streakCompleto);
  OK("perfil: anime conta e o quinto titulo mais visto entra nos quatro destaques");

  // Simkl's real anime shape: each item under "show", not "anime".
  { const char *comShow =
      "{\"movies\":[],\"shows\":[],"
      "\"anime\":[{\"show\":{\"title\":\"Frieren\",\"runtime\":24,\"ids\":{\"imdb\":\"tt22248376\"}},"
      "\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"watched_at\":\"2026-10-11T12:00:00Z\"},"
      "{\"number\":2,\"watched_at\":\"2026-10-12T12:00:00Z\"}]}]}]}";
    assert(simkl_perfil_ler(NULL, comShow, &d, agora));
    assert(d.plays == 2 && d.episodios == 2 && d.minutos == 48 && d.diasAtivosMes == 2);
    assert(d.nDestaques == 1 && !strcmp(d.destaques[0].id, "tt22248376"));
    CatItem v[4];
    const char *ptw =
      "{\"anime\":[{\"status\":\"plantowatch\",\"show\":{\"title\":\"Frieren\","
      "\"ids\":{\"simkl\":77,\"imdb\":\"tt22248376\"}}}]}";
    assert(simkl_ler_plantowatch(ptw, 1, v, 4) == 1 && !strcmp(v[0].imdb, "tt22248376"));
    assert(simkl_ler_plantowatch(ptw, 0, v, 4) == 0); }
  OK("perfil e plan to watch: anime sob \"show\" (forma real do Simkl) conta");
}

static void perfilStats(void) {
  static const char *settings =
    "{\"user\":{\"name\":\"Tolu no Simkl\",\"avatar\":\"https://simkl.in/avatars/tolu_100.jpg\"},"
    "\"account\":{\"id\":42,\"type\":\"free\"}}";
  static const char *itens =
    "{\"movies\":[{\"last_watched_at\":\"2026-10-10T20:00:00Z\","
      "\"movie\":{\"title\":\"Dune\",\"runtime\":120,\"ids\":{\"imdb\":\"tt1160419\"}}},"
      "{\"last_watched_at\":\"2026-09-30T20:00:00Z\","
      "\"movie\":{\"title\":\"Old\",\"runtime\":99,\"ids\":{\"imdb\":\"tt0000001\"}}}],"
    "\"shows\":[{\"show\":{\"title\":\"Severance\",\"runtime\":45,"
      "\"ids\":{\"imdb\":\"tt11280740\"}},\"seasons\":[{\"number\":2,\"episodes\":["
      "{\"number\":1,\"watched_at\":\"2026-10-11T19:00:00Z\"},"
      "{\"number\":2,\"runtime\":50,\"watched_at\":\"2026-10-11T20:00:00Z\"}]}]}],"
    "\"anime\":[]}";
  PerfilDados d;
  time_t agora = (time_t)(js_ms_iso("2026-10-12T12:00:00Z") / 1000);
  assert(simkl_perfil_ler(settings, itens, &d, agora));
  assert(!strcmp(d.nome, "Tolu no Simkl"));
  assert(strstr(d.avatar, "simkl.in/avatars"));
  assert(d.plays == 3 && d.filmes == 1 && d.episodios == 2);
  assert(d.minutos == 215 && d.diasAtivosMes == 2);
  assert(d.nDestaques == 2 && !strcmp(d.destaques[0].id, "tt11280740"));
  assert(d.destaques[0].plays == 2 && strstr(d.destaques[0].detalhe, "2"));
  OK("perfil: identidade e estatisticas mensais saem do Simkl; outro mes fica fora");
}

int main(int argc, char **argv) {
  (void)argv;
  if (argc > 1) {
    CatItem *v = calloc(12, sizeof *v);
    assert(v); tokenAtual = TOKEN; libraryFailure = 1;
    assert(simkl_plantowatch(v, 12) == -1);
    free(v); puts("#639 Simkl partial snapshot: PASS"); return 0;
  }
  char caminho[NVT_MAX]; nvt_set(caminho, sizeof caminho, "/nuvio-simkl-cw-XXXXXX");
  int fd = mkstemp(caminho), salvo = dup(1);
  FILE *f;
  char linha[512];
  int vazou = 0, deltaContado = 0;
  assert(fd >= 0 && salvo >= 0);
  fflush(stdout);
  dup2(fd, 1);

  semVinculo();
  leitores();
  retomada();
  maisMenos();
  perfilStats();
  perfilFalhas();
  perfilAnimeRanking();
  perfilRedeCasos();
  perfilBiblioteca();
  bibliotecaNaAbertura();
  bibliotecaDelta();
  simkl_esquecer();
  assert(!simkl_na_plantowatch("tt2788316"));

  fflush(stdout);
  dup2(salvo, 1);
  f = fopen(caminho, "r");
  assert(f);
  while (fgets(linha, sizeof linha, f)) {
    if (strstr(linha, TOKEN)) vazou = 1;
    // bibliotecaDelta's DELTA_D1: Show B replaced, Show C new.
    if (strstr(linha, "[simkl] library: delta since 2026-11-01T01:00:00Z: 2 item(s) in it, "
                      "1 library item(s) replaced, 0 removed\n"))
      deltaContado = 1;
  }
  fclose(f);
  unlink(caminho);
  assert(!vazou);
  OK("o token nunca aparece no stdout do modulo");
  assert(deltaContado);
  OK("delta: the log counts the delta's items, a new one included");
  // Por ultimo: a resposta inflada fica no cache sem afetar os demais cenarios.
  retomadaDupAlias();
  retomadaCheia();
  OK("retomadaCheia: 64 nunca-iniciados nao bloqueiam quem tem historico");
  retomadaListaLonga();
  retomadaPausaVelha();
  retomadaTemporadas();
  printf("simkl_cw: tudo ok\n");
  return 0;
}
