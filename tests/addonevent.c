#include "addonevent.h"
#include "rede.h"
#include "visto.h"
#include "salvos.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

// O roteamento real mora em addons.c/perfis.c; aqui ele e substituido por uma
// lista sintetica para observar exatamente os GETs que sairiam.
static AevDecl decls[4];
static int ativos[4];
static const char *bases[4];
static int nAddons;

void addons_lista_travar(void) {}
void addons_lista_destravar(void) {}
int addons_n(void) { return nAddons; }
const char *addons_base(int i) { return i >= 0 && i < nAddons ? bases[i] : ""; }
int addons_evento_aceita(int i, const char *resource, const char *tipo, const char *id) {
  const AevRecurso *r;
  if (i < 0 || i >= nAddons || !ativos[i]) return 0;
  if (!strcmp(resource, "player")) r = &decls[i].player;
  else if (!strcmp(resource, "library")) r = &decls[i].library;
  else return 0;
  return aev_decl_aceita(r, tipo, id);
}
int perfis_ativo(void) { return 1; }
int perfis_ativo_addons(void) { return 1; }

// Mesma politica de ws_base_segura para os casos do teste: HTTPS publico ou
// HTTP loopback. O teste nunca abre socket; rede_pedir abaixo captura.
int ws_base_segura(const char *base) {
  return base && (!strncasecmp(base, "https://", 8) || !strncasecmp(base, "http://127.0.0.1", 16));
}

static pthread_mutex_t envTrava = PTHREAD_MUTEX_INITIALIZER;
static char enviados[16][6144];
static int metodoGet[16], semCorpo[16], semRedirect[16];
static int nEnv;

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  pthread_mutex_lock(&envTrava);
  if (nEnv < 16) {
    snprintf(enviados[nEnv], sizeof enviados[0], "%s", p->url);
    metodoGet[nEnv] = p->metodo == NULL;
    semCorpo[nEnv] = p->corpo == NULL && p->n_corpo == 0;
    semRedirect[nEnv] = p->seguir == 0;
    nEnv++;
  }
  pthread_mutex_unlock(&envTrava);
  if (r) { r->status = 204; r->curl_erro = 0; }
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
static void (*salvosCb)(const CatItem *, int);
static VistoOuvinte vistoCb;
void salvos_ao_definir(void (*f)(const CatItem *, int)) { salvosCb = f; }
void visto_ao_marcar(VistoOuvinte fn) { vistoCb = fn; }
int cat_id_stream_por_id(const char *id, int t, int e, char *dst, unsigned tam) {
  (void)id; (void)t; (void)e;
  if (dst && tam) dst[0] = 0;
  return 0;
}

static int esperarEnvios(int n) {
  int i, v;
  for (i = 0; i < 200; i++) {
    pthread_mutex_lock(&envTrava);
    v = nEnv;
    pthread_mutex_unlock(&envTrava);
    if (v >= n) return 1;
    usleep(10000);
  }
  return 0;
}

static void testeManifesto(void) {
  AevDecl d;
  const char *m =
    "{\"id\":\"x\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\"],"
    "\"resources\":["
    "{\"name\":\"player\",\"types\":[\"series\"],\"idPrefixes\":[\"kitsu:\"]},"
    "{\"name\":\"library\",\"types\":[\"series\",\"movie\"],\"idPrefixes\":[\"tt\"]}"
    "]}";
  aev_decl_ler(m, &d);
  assert(d.player.presente && d.library.presente);
  assert(aev_decl_aceita(&d.player, "series", "kitsu:48239:1"));
  assert(!aev_decl_aceita(&d.player, "movie", "kitsu:48239"));
  assert(!aev_decl_aceita(&d.player, "series", "tt0898266:1:1"));
  assert(aev_decl_aceita(&d.library, "movie", "tt0133093"));
  assert(aev_decl_aceita(&d.library, "series", "tt0898266"));
  assert(!aev_decl_aceita(&d.library, "series", "kitsu:48239"));

  m = "{\"types\":[\"Movie\"],\"idPrefixes\":[\"tt\"],\"resources\":[\"player\"]}";
  memset(&d, 0, sizeof d);
  aev_decl_ler(m, &d);
  assert(d.player.presente && !d.library.presente);
  assert(aev_decl_aceita(&d.player, "movie", "tt0133093"));
  assert(!aev_decl_aceita(&d.player, "series", "tt0133093"));
  assert(!aev_decl_aceita(&d.player, "movie", "kitsu:1"));
}

static void testeUrl(void) {
  char out[6144];
  AevPar ex[3];
  ex[0].chave = "action"; ex[0].valor = "start";
  ex[1].chave = "currentTime"; ex[1].valor = "0";
  ex[2].chave = "duration"; ex[2].valor = "1465319";
  assert(aev_url("https://addon.example", "player", "series", "kitsu:48239:1",
                 ex, 3, out, sizeof out));
  assert(!strcmp(out, "https://addon.example/player/series/kitsu%3A48239%3A1/action=start&currentTime=0&duration=1465319.json"));

  ex[0].valor = "watched";
  ex[1].chave = "videoId"; ex[1].valor = "tt0898266:1:1,tt0898266:1:2";
  assert(aev_url("https://addon.example/token?lang=pl", "library", "series", "tt0898266",
                 ex, 2, out, sizeof out));
  assert(!strcmp(out, "https://addon.example/token/library/series/tt0898266/action=watched&videoId=tt0898266%3A1%3A1%2Ctt0898266%3A1%3A2.json?lang=pl"));
}

typedef struct { int n; char texto[3][256]; } Chunks;
static void cbChunks(const char *csv, int nNoLote, void *u) {
  Chunks *c = u;
  assert(c->n < 3);
  (void)nNoLote;
  snprintf(c->texto[c->n++], sizeof c->texto[0], "%s", csv);
}
static void testeChunks(void) {
  const char *ids[] = { "a", "b", "a", "c", "d" };
  Chunks c = {0};
  aev_videos_chunks(ids, 5, 2, cbChunks, &c);
  assert(c.n == 2);
  assert(!strcmp(c.texto[0], "a,b"));
  assert(!strcmp(c.texto[1], "c,d"));
  c.n = 0;
  aev_videos_chunks(ids, 5, 100, cbChunks, &c);
  assert(c.n == 1 && !strcmp(c.texto[0], "a,b,c,d"));
}

static void testeDespacho(void) {
  const char *videos[] = { "tt0898266:1:1", "tt0898266:1:2" };
  nAddons = 2;
  bases[0] = "https://addon.example/token?lang=pl";
  bases[1] = "https://outro.example";
  ativos[0] = ativos[1] = 1;
  memset(decls, 0, sizeof decls);
  decls[0].player.presente = 1;
  snprintf(decls[0].player.tipos, sizeof decls[0].player.tipos, "|series|");
  snprintf(decls[0].player.pref[0], AEV_PREF_TAM, "kitsu:");
  decls[0].player.nPref = 1;
  decls[0].library.presente = 1;
  snprintf(decls[0].library.pref[0], AEV_PREF_TAM, "tt");
  decls[0].library.nPref = 1;
  decls[1].player.presente = 1;   // sem types/idPrefixes: recebe tudo

  aev_player_evento(AEV_PLAYER_START, "series", "kitsu:48239:1", 0, 1465319);
  assert(esperarEnvios(2));
  {
    const char *primeiroAddon = "https://addon.example/token/player/series/kitsu%3A48239%3A1/action=start&currentTime=0&duration=1465319.json?lang=pl";
    const char *primeiroOutro = "https://outro.example/player/series/kitsu%3A48239%3A1/action=start&currentTime=0&duration=1465319.json";
    int iA = -1, iO = -1, z;
    for (z = 0; z < 2; z++) {
      if (!strcmp(enviados[z], primeiroAddon)) iA = z;
      if (!strcmp(enviados[z], primeiroOutro)) iO = z;
    }
    assert(iA >= 0 && iO >= 0);   // ordenacao garantida e por addon, nao entre addons
    assert(metodoGet[iA] && metodoGet[iO] && semCorpo[iA] && semCorpo[iO]);
    assert(semRedirect[iA] && semRedirect[iO]);
  }

  aev_player_evento(AEV_PLAYER_STOP, "series", "tt0108778", 64000, 1465319);
  assert(esperarEnvios(3));
  {
    const char *stopOutro = "https://outro.example/player/series/tt0108778/action=stop&currentTime=64000&duration=1465319.json";
    int iStop = -1, iOutroStart = -1, z;
    for (z = 0; z < 3; z++) {
      if (!strcmp(enviados[z], stopOutro)) iStop = z;
      if (strstr(enviados[z], "https://outro.example/player/series/kitsu")) iOutroStart = z;
    }
    assert(iStop >= 0 && iOutroStart >= 0 && iOutroStart < iStop);
  }

  aev_library_videos_evento(AEV_LIBRARY_WATCHED, "series", "tt0898266", videos, 2);
  assert(esperarEnvios(4));
  {
    const char *watched = "https://addon.example/token/library/series/tt0898266/action=watched&videoId=tt0898266%3A1%3A1%2Ctt0898266%3A1%3A2.json?lang=pl";
    int iWatched = -1, iAddonStart = -1, z;
    for (z = 0; z < 4; z++) {
      if (!strcmp(enviados[z], watched)) iWatched = z;
      if (strstr(enviados[z], "https://addon.example/token/player/series/kitsu")) iAddonStart = z;
    }
    assert(iWatched >= 0 && iAddonStart >= 0 && iAddonStart < iWatched);
  }

  // O gesto manual usa o ouvinte central de visto e vira o mesmo watched em
  // lote; item de servidor pessoal nunca sai.
  aev_iniciar();
  assert(vistoCb != NULL);
  {
    VistoPar pares[2] = { {1, 1}, {1, 2} };
    int antes = nEnv;
    vistoCb("tt0898266", "series", pares, 2, 1);
    assert(esperarEnvios(antes + 1));
    assert(strstr(enviados[antes], "/library/series/tt0898266/action=watched&videoId=tt0898266%3A1%3A1%2Ctt0898266%3A1%3A2.json") != NULL);
    antes = nEnv;
    vistoCb("jf:12345678.abcdef", "series", pares, 2, 1);
    usleep(50000);
    assert(nEnv == antes);
  }

  // Salvar/tirar usa o id do titulo mesmo quando o gesto veio de um card de
  // episodio; e libraryAdd/libraryRemove, nao watched.
  assert(salvosCb != NULL);
  {
    CatItem ci;
    int antes = nEnv;
    memset(&ci, 0, sizeof ci);
    snprintf(ci.imdb, sizeof ci.imdb, "tt0898266:1:2");
    snprintf(ci.tipo, sizeof ci.tipo, "series");
    salvosCb(&ci, 1);
    assert(esperarEnvios(antes + 1));
    assert(strstr(enviados[antes], "/library/series/tt0898266/action=libraryAdd.json") != NULL);
  }

  // Ids longos sao repartidos tambem por tamanho codificado, nao so por 100:
  // nenhuma URL capturada passa do limite de entrada de rede_pedir.
  {
    static char longos[20][AEV_ID_MAX];
    const char *refs[20];
    int i, z, antes = nEnv;
    for (i = 0; i < 20; i++) {
      memset(longos[i], ' ', AEV_ID_MAX - 1);
      longos[i][0] = 't'; longos[i][1] = 't';
      snprintf(longos[i] + AEV_ID_MAX - 8, 8, "%06d", i);
      longos[i][AEV_ID_MAX - 1] = 0;
      refs[i] = longos[i];
    }
    aev_library_videos_evento(AEV_LIBRARY_WATCHED, "series", "tt0898266", refs, 20);
    assert(esperarEnvios(antes + 2));
    for (z = antes; z < nEnv; z++) assert(strlen(enviados[z]) < 4000);
    assert(nEnv - antes > 1);
  }

}

int main(void) {
  testeManifesto();
  testeUrl();
  testeChunks();
  testeDespacho();
  puts("addonevent: ok");
  return 0;
}
