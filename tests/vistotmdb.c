// VISTOS DE ID SEM "tt" (tmdb:, jf:): cada titulo e so ele. O jornal da conta
// (contapend.c), o mapa de episodios, as desmarcacoes e a leitura da conta
// cortavam no primeiro ':' e todo "tmdb:NNN" virava "tmdb".
//
//   bash tests/vistotmdb.sh [caso]
#include "contapend.h"
#include "contalib.h"
#include "catalogo.h"
#include "visto.h"
#include "vistoep.h"
#include "vistonao.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OK(s) printf("ok  %s\n", s)
#define JF "jf:0a1b2c3d.0123456789abcdef0123456789abcdef"

// ---------------------------------------------------------------- dubles
static long long agora = 1759000000000LL;
static long long relogio(void) { return agora; }
int perfis_ativo(void) { return 1; }
int perfis_sessao_travar(uint64_t g) { return g == 0; }
uint64_t perfis_sessao_geracao(void) { return 0; }
int perfis_sessao_atual(uint64_t g) { return !g; }
void perfis_sessao_destravar(void) {}
int sessao_logada(void) { return 1; }
const char *sessao_usuario(void) { return "u-123"; }
const char *dados_cliente_id(void) { return "cliente-teste"; }

#define DISCO_MAX 4
static struct { char nome[128]; char *txt; } disco[DISCO_MAX];
static int discoAcha(const char *n) {
  for (int i = 0; i < DISCO_MAX; i++) if (disco[i].txt && !strcmp(disco[i].nome, n)) return i;
  return -1;
}
char *dados_ler(const char *n) { int i = discoAcha(n); return i < 0 ? NULL : strdup(disco[i].txt); }
int dados_gravar(const char *n, const char *c) {
  int i = discoAcha(n);
  if (i < 0) for (i = 0; i < DISCO_MAX && disco[i].txt; i++) {}
  if (i >= DISCO_MAX) return 0;
  snprintf(disco[i].nome, sizeof disco[i].nome, "%s", n);
  free(disco[i].txt);
  disco[i].txt = strdup(c);
  return 1;
}
int dados_apagar(const char *n) {
  int i = discoAcha(n);
  if (i >= 0) { free(disco[i].txt); disco[i].txt = NULL; }
  return 1;
}
static const char *arquivo(const char *n) { int i = discoAcha(n); return i < 0 ? "" : disco[i].txt; }
#define JORNAL "conta-pend-u-123.txt"
#define NAO "vistonao-u-123.txt"

// O historico de titulo: o que chegou, com o id e o instante.
static struct { char id[64]; int visto; long long ms; } hist[32];
static int nHist;
void cat_historico_definir_tempo(const char *i, const char *t, int v, long long ms) {
  (void)t;
  snprintf(hist[nHist].id, sizeof hist[0].id, "%s", i);
  hist[nHist].visto = v;
  hist[nHist++].ms = ms;
}
void cat_historico_definir_id(const char *i, const char *t, int v) { cat_historico_definir_tempo(i, t, v, 0); }
static int histDe(const char *id, long long *ms) {
  for (int i = nHist - 1; i >= 0; i--)
    if (!strcmp(hist[i].id, id)) { if (ms) *ms = hist[i].ms; return hist[i].visto; }
  return -1;
}

const char *i18n(const char *s) { return s; }
int ajustes_fonte_biblioteca(void) { return 0; }
void cat_remover_conta(const char *imdb) { (void)imdb; }
int cat_marcar_fonte_lote(const char *const *ids, int q, int f, int *p) { (void)ids; (void)q; (void)f; (void)p; return 0; }
char *contacache_ler(const char *s, int p, const char *u, long *q) {
  (void)s; (void)p; (void)u; (void)q; return NULL;
}
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_indice_por_imdb(const char *imdb) { (void)imdb; return -1; }
int cat_tipos_do_id(const char *id) { (void)id; return 0; }
void cat_definir_na_lista(int i, int n) { (void)i; (void)n; }
void cat_marcar_fonte(int i, int f) { (void)i; (void)f; }
int cat_acrescentar_lote(const CatItem *v, int q, int *s) { (void)v; (void)q; (void)s; return 0; }

static char enviado[1 << 14];
char *sessao_rpc(const char *fn, const char *corpo, int *st) {
  *st = 200;
  if (strstr(fn, "watched_items")) {
    size_t u = strlen(enviado);
    snprintf(enviado + u, sizeof enviado - u, "%s %s\n", fn, corpo);
  }
  return strdup("null");
}

static void reabrir(void) {
  vistoep_esquecer(); contapend_esquecer(); vistonao_esquecer();
  nHist = 0;
}
static void zerar(void) {
  for (int i = 0; i < DISCO_MAX; i++) { free(disco[i].txt); disco[i].txt = NULL; }
  reabrir();
  enviado[0] = 0;
}

int main(void) {
  VistoPar e1 = {1, 1};
  long long ms = 0, t1;
  contapend_relogio(relogio);
  contapend_sem_fio(1);
  vistonao_relogio(relogio);
  contalib_filtros(contapend_lista_oculta, contapend_visto_oculto_tipo);
  vistoep_lapides(vistonao_barra, vistonao_gesto);

  // Dois filmes tmdb: sao duas obras, no jornal e depois de reiniciar.
  zerar();
  assert(contapend_titulo("tmdb:551", "movie", 1) == 1);
  t1 = agora;
  assert(contapend_estado("tmdb:551", "movie", 0, 0, 0, 0) == 1);
  assert(contapend_estado("tmdb:552", "movie", 0, 0, 0, 0) == 0);
  agora += 1000;
  assert(contapend_titulo("tmdb:552", "movie", 1) == 1);
  assert(contapend_titulo("tmdb:552", "movie", 0) == 1);
  assert(contapend_estado("tmdb:551", "movie", 0, 0, 0, 0) == 1);
  assert(contapend_estado("tmdb:552", "movie", 0, 0, 0, 1) == 0);
  OK("dois filmes tmdb: marcados e desmarcados, um nao mexe no outro");

  assert(contapend_enviar() == 2);
  assert(strstr(enviado, "\"content_id\":\"tmdb:551\""));
  assert(strstr(enviado, "\"content_id\":\"tmdb:552\""));
  assert(!strstr(enviado, "\"content_id\":\"tmdb\""));
  OK("a conta recebe o content_id inteiro, no marcar e no desmarcar");

  reabrir();
  assert(contapend_aplicar_local() == 2);
  assert(histDe("tmdb:551", &ms) == 1 && ms == t1);
  assert(histDe("tmdb:552", NULL) == 0);
  OK("reinicio: o visto volta no titulo certo, com a data do gesto");

  // jf: fica inteiro aqui e nao sai para a conta.
  zerar();
  assert(contapend_titulo(JF, "movie", 1) == 1);
  assert(contapend_pendentes() == 0 && contapend_enviar() == 0 && !enviado[0]);
  reabrir();
  assert(contapend_aplicar_local() == 1);
  assert(histDe(JF, NULL) == 1);
  assert(contapend_estado("jf:0a1b2c3d.0123456789abcdef0123456789abcdee", "movie", 0, 0, 0, 0) == 0);
  assert(contapend_titulo(JF, "movie", 0) == 1);
  assert(contapend_estado(JF, "movie", 0, 0, 0, 1) == 0);
  assert(contapend_gesto(JF, "series", &e1, 1, 1, VISTO_CONTA | VISTO_TRAKT, NULL, 0));
  assert(contapend_pendentes() == 0 && contapend_enviar() == 0 && !enviado[0]);
  OK("jf: inteiro no jornal, sobrevive ao reinicio e nunca sai para a conta");

  // Episodios: mapa e desmarcacoes por obra, id comprido inteiro.
  zerar();
  vistoep_definir("tmdb:1234567890123:1:1", 1, 1, 1);
  vistoep_definir("tmdb:1234567890124", 1, 1, 0);
  assert(vistoep_estado("tmdb:1234567890123", 1, 1) == 1);
  assert(vistoep_estado("tmdb:1234567890124", 1, 1) == 0);
  vistonao_gesto("tmdb:1234567890123", &e1, 1, 0);
  vistonao_esquecer();
  assert(vistonao_barra("tmdb:1234567890123", 1, 1, 0) == 1);
  assert(vistonao_barra("tmdb:1234567890124", 1, 1, 0) == 0);
  vistonao_gesto(JF, &e1, 1, 0);
  vistonao_esquecer();
  assert(vistonao_barra(JF, 1, 1, 0) == 1);
  OK("episodios e desmarcacoes por obra, com id comprido, tambem apos reiniciar");

  // Entrada antiga "tmdb"/"jf": nao marca, nao sobe, sai na proxima gravacao.
  zerar();
  dados_gravar(JORNAL,
    "V\t+\t0\t1\ttmdb\tmovie\t0\t0\t1759000000000\t0\t\t\t4\n"
    "V\t+\t0\t1\tjf\tmovie\t0\t0\t1759000000000\t0\t\t\t4\n"
    "V\t-\t0\t1\tkitsu\tseries\t1\t1\t1759000000000\t0\t\t\t4\n"
    "V\t+\t0\t1\ttt0133093\tmovie\t0\t0\t1759000000000\t0\t\t\t4\n");
  assert(contapend_pendentes() == 1);
  assert(contapend_aplicar_local() == 1 && histDe("tmdb", NULL) == -1 && histDe("jf", NULL) == -1);
  assert(histDe("tt0133093", NULL) == 1);
  assert(contapend_estado("tmdb:551", "movie", 0, 0, 0, 0) == 0);
  assert(contapend_estado("tmdb", "movie", 0, 0, 0, 0) == 0);
  assert(contapend_titulo("tmdb", "movie", 1) == 0 && contapend_titulo("jf", "movie", 1) == 0);
  assert(contapend_enviar() == 1);
  assert(strstr(enviado, "\"content_id\":\"tt0133093\""));
  assert(!strstr(enviado, "\"content_id\":\"tmdb\"") && !strstr(enviado, "\"content_id\":\"jf\"") &&
         !strstr(enviado, "kitsu"));
  assert(!strstr(arquivo(JORNAL), "\ttmdb\t") && !strstr(arquivo(JORNAL), "\tjf\t") &&
         !strstr(arquivo(JORNAL), "kitsu") && strstr(arquivo(JORNAL), "tt0133093"));
  OK("jornal antigo: prefixo sem numero e ignorado e sai; o resto fica");

  zerar();
  dados_gravar(NAO, "1\ttmdb\t1\t1\t1759000000000\n1\ttt0133093\t1\t1\t1759000000000\n");
  assert(vistonao_n() == 1);
  vistonao_gesto("tmdb", &e1, 1, 0);
  assert(vistonao_n() == 1);
  OK("desmarcacao antiga \"tmdb\" nao barra ninguem");

  // Linha da conta com content_id "tmdb": nao marca nada. A inteira marca.
  zerar();
  assert(contalib_ler_vistos(
    "[{\"content_id\":\"tmdb\",\"content_type\":\"movie\",\"watched_at\":1759000000000},"
    "{\"content_id\":\"tmdb\",\"content_type\":\"series\",\"season\":1,\"episode\":1,\"watched_at\":1759000000000},"
    "{\"content_id\":\"tmdb:551\",\"content_type\":\"movie\",\"watched_at\":1759000000000},"
    "{\"content_id\":\"" JF "\",\"content_type\":\"movie\",\"watched_at\":1759000000000}]") == 2);
  contalib_aplicar_vistos();
  assert(histDe("tmdb", NULL) == -1 && vistoep_conhecido("tmdb") == 0);
  assert(vistoep_estado("tmdb", 1, 1) == -1 && vistoep_estado("tmdb:551", 1, 1) == -1);
  assert(histDe("tmdb:551", NULL) == 1 && histDe(JF, NULL) == 1);
  OK("linha da conta \"tmdb\" nao marca nada; tmdb:551 e jf: inteiros marcam");

  // Trakt e Simkl so recebem tt: o destino nao nasce para os outros, senao a
  // pendencia nunca seria quitada.
  zerar();
  assert(contapend_gesto("tmdb:551", "movie", NULL, 0, 1, VISTO_CONTA | VISTO_TRAKT | VISTO_SIMKL, NULL, 0));
  assert(contapend_pendentes() == 1 && contapend_enviar() == 1);
  assert(contapend_pendentes() == 0);
  assert(contapend_gesto("kitsu:7442", "series", &e1, 1, 1, VISTO_TRAKT | VISTO_SIMKL, NULL, 0));
  assert(contapend_pendentes() == 0);
  assert(contapend_estado("kitsu:7442", "series", 1, 1, 0, 0) == 1);
  assert(contapend_gesto("tt0133093", "movie", NULL, 0, 1, VISTO_TRAKT | VISTO_SIMKL, NULL, 0));
  assert(contapend_pendentes() == 1);
  OK("tmdb:/kitsu: sem destino Trakt ou Simkl; tt continua com os dois");

  // Jornal cheio: a marca de servidor pessoal so existe aqui e sai por ultimo.
  zerar();
  {
    size_t tam = 64u * (CONTAPEND_MAX + 1), u = 0;
    char *j = malloc(tam);
    assert(j);
    for (int i = 0; i < CONTAPEND_MAX; i++)
      u += (size_t)snprintf(j + u, tam - u, "V\t+\t1\t1\ttt%07d\tmovie\t0\t0\t%lld\t%lld\t\t\t0\n",
                            i + 1, 1759000000000LL + i, 1759000000000LL + i);
    dados_gravar(JORNAL, j);
    free(j);
  }
  agora = 1758000000000LL;  // a de jf: e a mais velha de todas, e mesmo assim fica
  assert(contapend_titulo(JF, "movie", 1) == 1);
  assert(contapend_titulo("tt9000001", "movie", 1) == 1);
  assert(contapend_titulo("tt9000002", "movie", 1) == 1);
  reabrir();
  assert(contapend_estado(JF, "movie", 0, 0, 0, 0) == 1);
  assert(contapend_estado("tt9000002", "movie", 0, 0, 0, 0) == 1);
  assert(contapend_estado("tt0000001", "movie", 0, 0, 0, 0) == 0);
  assert(contapend_estado("tt0000004", "movie", 0, 0, 0, 0) == 1);
  OK("jornal cheio: saem as confirmadas da conta, a de jf: fica");

  // tt: como antes.
  zerar();
  assert(contapend_gesto("tt0903747:1:1", "series", &e1, 1, 1, VISTO_CONTA, NULL, 0));
  assert(contapend_enviar() == 1);
  assert(strstr(enviado, "\"content_id\":\"tt0903747\""));
  assert(strstr(arquivo(JORNAL), "\ttt0903747\t"));
  assert(contapend_estado("tt0903747", "series", 1, 1, 0, 0) == 1);
  OK("tt: sem mudanca");
  zerar();
  return 0;
}
