// Unit test for Pilar D episode watched/progress merge in src/extras.c (preserving Trakt state).
#define NUVIO_TRAILER_TEST
#include "../src/extras.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static SrvEp fakeSrv[8];
static int fakeSrvN;
static int vistoEpMarks[8][3];
static int nVistoEpMarks;
static int traktContar = 12;

int perfis_ativo(void) { return 1; }
int ajustes_jellyfin_ligado(void) { return 1; }
int dados_apagar(const char *n) { (void)n; return 1; }
int dados_gravar_leve(const char *n, const char *c) { (void)n; (void)c; return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
void cat_historico_definir_id(const char *id, const char *t, int v) { (void)id; (void)t; (void)v; }
int cat_indice_por_imdb(const char *id) { (void)id; return -1; }
int cat_duracao(int i) { (void)i; return 0; }
int ajustes_tmdb_ligado(void) { return 0; }
int ajustes_tmdb_ficha(void) { return 0; }
int ajustes_tmdb_datas(void) { return 0; }
int ajustes_tmdb_trailers(void) { return 0; }
int ajustes_tmdb_col(void) { return 0; }
int ajustes_tmdb_prod(void) { return 0; }
int ajustes_tmdb_mais(void) { return 0; }
int ajustes_tmdb_eps(void) { return 0; }
int ajustes_imdb_ligado(void) { return 0; }
int ajustes_mdblist_ligado(void) { return 0; }
const char *ajustes_tmdb_idioma(void) { return "en-US"; }
int ajustes_idioma(void) { return 1; }
int ajustes_idioma_ingles(void) { return 1; }
const char *desc_tmdb_idioma(void) { return "en-US"; }
const char *desc_chave_tmdb(void) { return ""; }
void imdbnota_alias_tmdb(const char *i, long t, int s) { (void)i; (void)t; (void)s; }
const char *rede_url_log(const char *u, char *d, unsigned t) { snprintf(d, t, "%s", u ? u : ""); return d; }
unsigned long long cat_historico_geracao(void) { return 1; }
const char *ling_audio_preferencia(void) { return "eng"; }
int trakt_conectado(void) { return 1; }
int trakt_ativo(void) { return 1; }
unsigned long long trakt_credencial_geracao(void) { return 1; }
int trakt_cabecalhos(const char **cab, char *aut, size_t nAut, char *chave, size_t nChave) {
  snprintf(aut, nAut, "Authorization: Bearer trakt-tok");
  snprintf(chave, nChave, "trakt-api-key: key");
  cab[0] = aut; cab[1] = chave; cab[2] = NULL;
  return 1;
}
int trakt_cabecalhos_publicos(const char **cab, char *chave, size_t nChave) {
  snprintf(chave, nChave, "trakt-api-key: key");
  cab[0] = chave; cab[1] = NULL;
  return 1;
}
const char *trakt_token(void) { return "trakt-tok"; }
int trakt_historico_aplicar(const char *id, const char *t, int v, unsigned long long g, unsigned long long cg) {
  (void)id; (void)t; (void)v; (void)g; (void)cg; return 0;
}
int contalib_vistos_do_titulo(const char *id, int *d) { (void)id; if (d) *d = 0; return 0; }
const char *nuvem_trakt_cliente(void) { return ""; }
int servidores_episodios(const char *id, SrvEp *out, int max) {
  (void)id;
  pthread_mutex_lock(&trava);
  epProg[0].t = 1; epProg[0].e = 5; epProg[0].pct = 77;
  nEpProg = 1;
  pthread_mutex_unlock(&trava);
  int n = fakeSrvN < max ? fakeSrvN : max;
  if (n > 0) memcpy(out, fakeSrv, sizeof(SrvEp) * (size_t)n);
  return n;
}
void vistoep_registrar_trakt_sessao(const char *id, const char *json, uint64_t sessao) { (void)id; (void)json; (void)sessao; }
int vistoep_contar(const char *id) { (void)id; return traktContar; }
int vistoep_total(const char *id) { (void)id; return 20; }
unsigned vistoep_revisao(void) { return 1; }
int vistoep_primeiro_nao_visto(const char *id, int *t, int *e) { (void)id; (void)t; (void)e; return 0; }
void vistoep_fonte_log(const char *id, const char *fonte, const VistoFonte *c) { (void)id; (void)fonte; (void)c; }
int vistoep_estado(const char *id, int t, int e) {
  (void)id;
  for (int i = nVistoEpMarks - 1; i >= 0; i--)
    if (vistoEpMarks[i][0] == t && vistoEpMarks[i][1] == e) return vistoEpMarks[i][2];
  return 0;
}
int vistoep_fonte_se_sessao(const char *id, int t, int e, int visto, long long ms, VistoFonte *c, uint64_t sessao) {
  (void)id; (void)ms; (void)c; (void)sessao;
  if (nVistoEpMarks < 8) {
    vistoEpMarks[nVistoEpMarks][0] = t;
    vistoEpMarks[nVistoEpMarks][1] = e;
    vistoEpMarks[nVistoEpMarks][2] = visto;
    nVistoEpMarks++;
  }
  return 1;
}
void agenda_marcar_dia(const char *id, const char *d, const char *t) { (void)id; (void)d; (void)t; }
void marco(const char *n) { (void)n; }
const char *rede_url_publica(const char *u, char *d, unsigned t) { snprintf(d, t, "%s", u); return d; }
char *rede_baixar_teste(const char *u, int s) { (void)u; (void)s; return NULL; }
char *rede_baixar_com_teste(const char *u, int s, const char *const *h) {
  (void)s; (void)h;
  if (strstr(u, "/sync/playback/episodes")) {
    return strdup("[{\"episode\":{\"season\":1,\"number\":1},\"progress\":45}]");
  }
  if (strstr(u, "/progress/watched")) {
    return strdup("{\"completed\":12,\"aired\":20,\"seasons\":[{\"number\":1,\"episodes\":[{\"number\":1,\"completed\":true},{\"number\":4,\"completed\":true}]}]}");
  }
  return NULL;
}
char *rede_baixar_st_teste(const char *u, int s, const char *const *h, int *st) {
  (void)u; (void)s; (void)h; if (st) *st = 0; return NULL;
}
char *rede_postar_teste(const char *u, int s, const char *const *h, const char *c) {
  (void)u; (void)s; (void)h; (void)c; return NULL;
}
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; memset(r, 0, sizeof *r); return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
const char *posterprov_buscar(const char *i, const char *t, const char *c, long tm) { (void)i; (void)t; (void)c; (void)tm; return NULL; }
void arteurl_definir_imdb(const char *id, const char *t, const char *u) { (void)id; (void)t; (void)u; }
int imdbnota_buscar(const char *id, double *n, int *v) { (void)id; (void)n; (void)v; return 0; }
void notasfontes_definir(const char *id, const int *n) { (void)id; (void)n; }
const char *notasfontes_ler(const char *id, int *n) { (void)id; (void)n; return NULL; }
void intro_limpar(void) {}
void intro_definir(const char *id, double a, double b) { (void)id; (void)a; (void)b; }
int comentordem_ordenar(void *c, int n) { (void)c; (void)n; return 0; }

int main(void) {
  fakeSrvN = 3;
  memset(fakeSrv, 0, sizeof fakeSrv);
  fakeSrv[0].temporada = 1; fakeSrv[0].episodio = 2; fakeSrv[0].retomadoTicks = 300000000LL; fakeSrv[0].duracaoTicks = 1000000000LL;
  fakeSrv[1].temporada = 1; fakeSrv[1].episodio = 3; fakeSrv[1].visto = 1; fakeSrv[1].vistoMs = 2000;
  fakeSrv[2].temporada = 1; fakeSrv[2].episodio = 4; fakeSrv[2].desmarcado = 1; fakeSrv[2].vistoMs = 3000;
  vistos[1][4] = 1;

  extras_pedir("tt0900001", 1, 0);
  int merged = 0;
  for (int i = 0; i < 300; i++) {
    pthread_mutex_lock(&trava);
    merged = (progressoPronto && nEpProg == 2 && vistos[1][3] == 1 && vistos[1][4] == 0);
    pthread_mutex_unlock(&trava);
    if (merged) break;
    usleep(10000);
  }
  assert(merged);
  pthread_mutex_lock(&trava);
  assert(epsVistos == 12 && epsExibidos == 20 && vistos[1][1] == 1);
  int gotE5 = 0, gotE2 = 0;
  for (int i = 0; i < nEpProg; i++) {
    if (epProg[i].t == 1 && epProg[i].e == 5) { assert(epProg[i].pct == 77); gotE5 = 1; }
    if (epProg[i].t == 1 && epProg[i].e == 2) { assert(epProg[i].pct == 30); gotE2 = 1; }
  }
  assert(gotE5 && gotE2);
  assert(vistos[1][3] == 1 && vistos[1][4] == 0);
  pthread_mutex_unlock(&trava);
  puts("extras_merge_pilar_d: Trakt-preserving local episode merge PASS");
  return 0;
}
