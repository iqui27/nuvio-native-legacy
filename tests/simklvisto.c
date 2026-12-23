// Simkl's watched episodes on the show page (simklvisto.c), with the real map
// (vistoep.c) and matcher, a fake library and fake provider lists.
#define NV_PERFIL_SESSAO_FORTE   // the profile functions below must win over the weak ones
#include "../src/simklvisto.c"
#include <assert.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t sessao = 7;
uint64_t perfis_sessao_geracao(void) { return sessao; }
int perfis_sessao_atual(uint64_t g) { return g == sessao; }
int perfis_sessao_travar(uint64_t g) { return g == sessao; }
void perfis_sessao_destravar(void) {}

static int ativo = 1, temBib = 1, conferidas, pedidas[3];
static SimklepsEp bib[16]; static int nBib;
static const char *refCorpo[3];

int simkl_ativo(void) { return ativo; }
static pthread_t conferiu;
void simkl_biblioteca_conferir(void) {
  conferiu = pthread_self();
  __atomic_add_fetch(&conferidas, 1, __ATOMIC_RELEASE);
}
static int conferidasApos(int n) {   // waits for the n-th, and for one too many
  for (int i = 0; i < 2000 && __atomic_load_n(&conferidas, __ATOMIC_ACQUIRE) < n; i++) usleep(1000);
  usleep(20000);
  return __atomic_load_n(&conferidas, __ATOMIC_ACQUIRE);
}
int simkl_eps_vistos(const char *imdb, SimklepsEp **eps, long long **ms, uint64_t s) {
  assert(!strncmp(imdb, "tmdb:", 5) ? !strchr(imdb + 5, ':') : !strchr(imdb, ':'));   // never "tt1:2:8"
  assert(s == sessao);
  *eps = NULL; *ms = NULL;
  if (!temBib) return -1;
  *eps = malloc(sizeof bib); *ms = calloc(16, sizeof **ms);
  memcpy(*eps, bib, sizeof bib);
  return nBib;
}
// The provider. `segurar` = it does not answer until soltar().
static pthread_mutex_t gm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t gc = PTHREAD_COND_INITIALIZER;
static int segurar, esperando;
static char *ref(const char *imdb, SimklepsFonte f) {
  pthread_mutex_lock(&gm);
  assert(!strcmp(imdb, "tt1") || !strcmp(imdb, "tmdb:77"));
  pedidas[f]++;
  esperando++; pthread_cond_broadcast(&gc);
  while (segurar) pthread_cond_wait(&gc, &gm);
  esperando--;
  char *r = refCorpo[f] ? strdup(refCorpo[f]) : NULL;
  pthread_mutex_unlock(&gm);
  return r;
}
static void prender(void) { pthread_mutex_lock(&gm); segurar = 1; pthread_mutex_unlock(&gm); }
static void soltar(void) { pthread_mutex_lock(&gm); segurar = 0; pthread_cond_broadcast(&gc); pthread_mutex_unlock(&gm); }
static void noServidor(void) { pthread_mutex_lock(&gm); while (!esperando) pthread_cond_wait(&gc, &gm); pthread_mutex_unlock(&gm); }
static void calmo(void) {   // no download left
  for (int i = 0; i < 5000; i++) {
    int b = 0;
    pthread_mutex_lock(&trava);
    for (int k = 0; k < VAGAS; k++) b |= vagas[k].buscando;
    pthread_mutex_unlock(&trava);
    if (!b) return;
    usleep(1000);
  }
  assert(!"the background thread never ended");
}
static void bibDefinir(const SimklepsEp *e, int n) { memcpy(bib, e, sizeof *e * (size_t)n); nBib = n; }

#define V(t, e, d, nome) "{\"id\":\"tt1:" #t ":" #e "\",\"season\":" #t ",\"episode\":" #e ",\"released\":\"" d "T00:00:00.000Z\",\"title\":\"" nome "\"}"
#define CORPO(...) "{\"meta\":{\"id\":\"tt1\",\"name\":\"X\",\"videos\":[" __VA_ARGS__ "]}}"
// The same four episodes: one season on TMDB, two on TVDB.
static const char TMDB[] = CORPO(V(0,1,"2019-01-01","Special") "," V(1,2,"2020-02-01","Bravo") "," V(1,1,"2020-01-01","Alpha") ","
                                 V(1,3,"2020-03-01","Charlie") "," V(1,4,"2020-04-01","Delta") "," V(1,4,"2020-04-01","Delta again") "," V(2,1,"2021-01-01","Echo"));
static const char TVDB[] = CORPO(V(1,1,"2020-01-01","Alpha") "," V(1,2,"2020-02-01","Bravo") "," V(2,1,"2020-03-01","Charlie") ","
                                 V(2,2,"2020-04-01","Delta") "," V(3,1,"2021-01-01","Echo"));
static const SimklepsEp TRES[] = { {{1,1},{1,1}}, {{1,2},{1,2}}, {{2,1},{1,3}}, {{2,2},{1,4}} };

static int visto(int t, int e) { return vistoep_estado("tt1", t, e); }
static void zerar(void) {   // a new session, as a profile change does
  vistoep_esquecer(); sessao++; temBib = 1; ativo = 1; conferidas = 0;
  memset(pedidas, 0, sizeof pedidas); memset(refCorpo, 0, sizeof refCorpo);
}

int main(void) {
  simklvisto_referencia(ref);
  bibDefinir(TRES, 3);

  zerar();
  simklvisto_lista("tt1:1:2", SIMKLEPS_NUVIO, TMDB, sessao);
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(1,3) == 1 && visto(1,4) == -1 && visto(2,1) == -1);
  assert(conferidas == 1 && !pedidas[1] && !pedidas[2]);
  puts("ok  Nuvio list: TMDB numbers, nothing else marked, no extra download");

  zerar();
  simklvisto_lista("tt1", SIMKLEPS_CINEMETA, TVDB, sessao);
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == 1 && visto(2,2) == -1 && visto(1,3) == -1);
  puts("ok  Cinemeta list: TVDB numbers");

  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB; refCorpo[SIMKLEPS_CINEMETA] = TVDB;
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  calmo();
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == 1 && visto(1,3) == -1);
  assert(pedidas[1] == 1 && !pedidas[2]);
  simklvisto_refazer(); calmo();
  assert(visto(2,1) == 1 && pedidas[1] == 1);
  puts("ok  add-on list: Nuvio's own is enough, and is asked for once");

  // Never a part of the marks: Play would go to a wrong episode in between.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  noServidor();
  simklvisto_refazer();
  assert(vistoep_n() == 0);
  soltar(); calmo();
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == 1);
  prender();   // the same page again: the marks it has stay
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  assert(visto(2,1) == 1);
  soltar(); calmo();
  // Nuvio's list shown before, now an add-on's: the old numbers do not stay.
  zerar();
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  assert(visto(1,3) == 1);
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  noServidor();
  assert(visto(1,3) == -1 && visto(1,1) == 1 && visto(2,1) == -1);
  soltar(); calmo();
  assert(visto(2,1) == 1);
  puts("ok  the marks wait for the comparison and arrive together");

  // Asked for while the add-on is still answering.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  simklvisto_antecipar("tt1:1:2", sessao);
  calmo();
  assert(pedidas[1] == 1 && !pedidas[2] && vistoep_n() == 0);
  simklvisto_antecipar("tt1", sessao); calmo();
  assert(pedidas[1] == 1);
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == 1 && pedidas[1] == 1);
  zerar();   // the add-on is faster than Nuvio
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_antecipar("tt1", sessao);
  noServidor();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  assert(vistoep_n() == 0);
  soltar(); calmo();
  assert(visto(2,1) == 1 && pedidas[1] == 1 && !pedidas[2]);
  zerar();   // equal numbers, not in the library, not linked, another profile
  bibDefinir(TRES, 2);
  simklvisto_antecipar("tt1", sessao);
  bibDefinir(TRES, 0);
  simklvisto_antecipar("tt1", sessao);
  bibDefinir(TRES, 3);
  temBib = 0; simklvisto_antecipar("tt1", sessao); temBib = 1;
  ativo = 0; simklvisto_antecipar("tt1", sessao); ativo = 1;
  simklvisto_antecipar("tt1", sessao - 1);
  simklvisto_antecipar("kitsu:1", sessao);
  simklvisto_antecipar(NULL, sessao);
  calmo();
  assert(!pedidas[1] && !pedidas[2]);
  puts("ok  the comparison list comes while the add-on answers, only when needed");

  zerar();
  refCorpo[SIMKLEPS_CINEMETA] = TVDB;   // Nuvio fails or has an empty list
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  calmo();
  assert(visto(2,1) == 1 && pedidas[1] == 1 && pedidas[2] == 1);
  puts("ok  add-on list: without Nuvio's, Cinemeta's");

  // A slow provider: this show waits for its marks, the others do not.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);   // returns while it downloads
  noServidor();
  assert(vistoep_n() == 0);
  simklvisto_lista("tt2", SIMKLEPS_NUVIO, TMDB, sessao);   // the next show has its marks meanwhile
  assert(vistoep_estado("tt2", 1, 3) == 1);
  simklvisto_refazer();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);   // back to it: no second download
  soltar(); calmo();
  assert(visto(2,1) == 1 && pedidas[1] == 1);              // and it is finished though tt2 came after
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);   // reopened: nothing blinks, nothing is asked
  assert(visto(2,1) == 1 && pedidas[1] == 1);
  puts("ok  slow provider: other shows do not wait, no repeat");

  // The page turns to Nuvio's list during the download.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  noServidor();
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  soltar(); calmo();
  assert(visto(1,3) == 1 && visto(2,1) == -1);
  puts("ok  the list changes during a download: the marks are the new list's");

  // Another profile during the download.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  noServidor();
  vistoep_esquecer(); sessao++;
  soltar(); calmo();
  assert(vistoep_n() == 0);
  puts("ok  another profile during a download: nothing is written");

  // More shows than are kept: the answer finds nobody and is dropped.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  prender();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);
  noServidor();
  temBib = 0;
  for (int i = 0; i < VAGAS; i++) { char id[16]; snprintf(id, sizeof id, "tt%d", 100 + i); simklvisto_lista(id, SIMKLEPS_NUVIO, TMDB, sessao); }
  assert(!vagaDe("tt1", sessao));
  soltar(); usleep(50000); calmo();
  assert(visto(2,1) == -1);
  puts("ok  a show no longer kept: the late answer is dropped");

  zerar();
  simklvisto_lista("tt1", SIMKLEPS_ADDON, TVDB, sessao);   // neither provider answers
  calmo();
  assert(pedidas[1] == 1 && pedidas[2] == 1);
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == -1 && visto(1,3) == -1);
  puts("ok  add-on list, nothing to compare with: only the certain ones");

  zerar();
  temBib = 0;
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  assert(visto(1,1) == -1);
  temBib = 1;
  simklvisto_refazer();
  assert(visto(1,1) == 1 && visto(1,3) == 1);
  puts("ok  the list first, the library later");

  // Unwatched on another device.
  { VistoPar meu = { 1, 4 };
    vistoep_marcar_lote("tt1", &meu, 1, 1);
    bibDefinir(TRES, 1);
    simklvisto_refazer();
    assert(visto(1,1) == 1 && visto(1,2) == -1 && visto(1,3) == -1);
    assert(visto(1,4) == 1);
    simklvisto_refazer();
    assert(visto(1,1) == 1 && visto(1,4) == 1);
    bibDefinir(TRES, 3); }
  puts("ok  what Simkl takes back goes, the person's own mark stays");

  zerar();
  vistoep_fonte("tt1", 1, 2, 1, 0, NULL);   // the account had it first
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  bibDefinir(TRES, 1);
  simklvisto_refazer();
  assert(visto(1,2) == 1 && visto(1,3) == -1);
  bibDefinir(TRES, 3);
  zerar();
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  vistoep_fonte("tt1", 1, 2, 1, 0, NULL);   // and the account after Simkl
  { VistoPar m = {1,3}; vistoep_marcar_lote("tt1", &m, 1, 1); }   // and the person
  bibDefinir(TRES, 1);
  simklvisto_refazer();
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(1,3) == 1);
  bibDefinir(TRES, 3);
  puts("ok  a mark anyone else made is not taken back, whoever came first");

  // The list changes provider in the middle of the session.
  zerar();
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  simklvisto_lista("tt1", SIMKLEPS_CINEMETA, TVDB, sessao);
  assert(visto(1,1) == 1 && visto(1,2) == 1 && visto(2,1) == 1 && visto(2,2) == -1);
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  assert(visto(1,3) == 1 && visto(2,1) == -1);
  puts("ok  another provider's list: the marks move to its numbers");

  // Trakt writes 0 on what it does not have.
  vistoep_fonte("tt1", 1, 3, 0, 0, NULL);
  assert(visto(1,3) == 1);
  assert(vistoep_contar("tt1") == 3 && vistoep_contar_sem_simkl("tt1") == 0);
  puts("ok  another source's \"not watched\" does not hide Simkl's mark");

  // Another profile: nothing of the previous one is written.
  { uint64_t velha = sessao;
    zerar();
    simklvisto_refazer();
    assert(vistoep_n() == 0);
    simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, velha);
    assert(vistoep_n() == 0); }
  puts("ok  a list of an earlier session writes nothing");

  // Opened with Simkl not linked: linked afterwards, its marks come with the
  // library, though the page does not load its list again.
  zerar();
  ativo = temBib = 0;
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
  assert(vistoep_n() == 0 && !conferidas);
  ativo = temBib = 1;
  simklvisto_refazer();
  assert(visto(1,1) == 1 && visto(1,3) == 1);
  puts("ok  a page opened before linking has its marks after it");

  zerar();
  simklvisto_lista("kitsu:1", SIMKLEPS_ADDON, TMDB, sessao);
  simklvisto_lista(NULL, SIMKLEPS_ADDON, TMDB, sessao);
  simklvisto_lista("tt1", SIMKLEPS_ADDON, NULL, sessao);
  simklvisto_lista("tt1", SIMKLEPS_ADDON, "{\"meta\":{\"videos\":[]}}", sessao);
  assert(vistoep_n() == 0);
  puts("ok  other IDs and empty lists do nothing");

  // A page known only by its TMDB number, as some catalogues open them.
  zerar();
  refCorpo[SIMKLEPS_NUVIO] = TMDB;
  simklvisto_antecipar("tmdb:77:1:2", sessao); calmo();
  assert(pedidas[1] == 1);
  simklvisto_lista("tmdb:77", SIMKLEPS_ADDON, TVDB, sessao); calmo();
  assert(vistoep_estado("tmdb:77", 1, 1) == 1 && vistoep_estado("tmdb:77", 2, 1) == 1);
  assert(vistoep_estado("tmdb:77", 1, 3) == -1 && vistoep_estado("tmdb:78", 1, 1) == -1 && pedidas[1] == 1);
  simklvisto_lista("tmdb:78", SIMKLEPS_NUVIO, TMDB, sessao);   // two of them do not mix
  assert(vistoep_estado("tmdb:78", 1, 3) == 1 && vistoep_estado("tmdb:77", 1, 3) == -1);
  { int antes = vistoep_n();
    simklvisto_lista("tmdb:", SIMKLEPS_NUVIO, TMDB, sessao);
    simklvisto_lista("tmdb:m77", SIMKLEPS_NUVIO, TMDB, sessao);
    simklvisto_lista("tvdb:77", SIMKLEPS_NUVIO, TMDB, sessao);
    assert(vistoep_n() == antes); }
  puts("ok  a page opened by its TMDB number has its marks");

  // Unlinked: the marks go and do not come back with the page; linked again they
  // do, without opening it.
  zerar();
  simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao); calmo();
  { int antes = vistoep_n();
    assert(antes > 0);
    ativo = temBib = 0;
    simklvisto_esquecer();
    assert(!vistoep_n());
    simklvisto_refazer(); simklvisto_lista("tt1", SIMKLEPS_NUVIO, TMDB, sessao);
    assert(!vistoep_n());
    ativo = temBib = 1;
    simklvisto_refazer(); calmo();
    assert(vistoep_n() == antes); }
  puts("ok  unlinking takes the marks away");

  // Reopened with the list in memory: only the library is looked at, off this
  // thread, and not once per visit.
  zerar();
  pthread_mutex_lock(&trava);   // marks being worked out do not hold the page
  simklvisto_reaberta();
  assert(conferidasApos(1) == 1 && !pthread_equal(conferiu, pthread_self()));
  pthread_mutex_unlock(&trava);
  simklvisto_reaberta(); simklvisto_reaberta();
  assert(conferidasApos(1) == 1);
  sessao++;   // another profile has its own library
  simklvisto_reaberta();
  assert(conferidasApos(2) == 2);
  zerar(); ativo = 0;
  simklvisto_reaberta();
  assert(conferidasApos(0) == 0);
  ativo = 1;
  puts("ok  a page opened again looks at the library, without waiting for it");

  puts("simklvisto ok");
  return 0;
}
