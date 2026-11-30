// Onda 3 Lote B — aquecimento Trakt/Simkl, durabilidade sense-importacao-p<N>.txt
// e calibracao interativa "Escolha 5 para comecar".
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "../src/farolsinal.h"
#include "../src/farolconsent.h"
#include "../src/farolrec.h"
#include "../src/faroltexto.h"
#include "../src/farolanel.h"
#include "../src/lembrete.h"
#include "../src/progresso.h"
#include "../src/rede.h"
#include "../src/senseacao.h"
#include "../src/visto.h"

#include <assert.h>
#include <dirent.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define OK(c, msg) do { if (!(c)) { fprintf(stderr, "sense_aquecimento: FALHA %s:%d: %s\n", __FILE__, __LINE__, msg); exit(1); } } while (0)

static _Atomic long long T_now = 1767225600LL + 40LL * 86400LL;
static _Atomic uint32_t T_ms = 10000000u;
static long long fakeS(void) { return T_now; }
static uint32_t fakeMs(void) { return T_ms; }
static int diaNow(void) { return (int)((T_now - 1767225600LL) / 86400LL); }

static char T_dir[512];
static _Atomic int T_perfil = 1;
static _Atomic uint64_t T_sessao = 1;
static _Atomic int T_infantil = 0;
static _Atomic int T_travado = 0;
static _Atomic int T_seguro = 0;
static _Atomic int T_gostoAtualizadoN = 0;
static _Atomic int T_gostoAtualizadoFundoN = 0;

const char *dados_dir(void) { return T_dir; }
const char *sessao_usuario(void) { return "conta-lote-b"; }
int perfis_ativo(void) { return T_perfil; }
uint64_t perfis_sessao_geracao(void) { return T_sessao; }
int perfis_sessao_atual(uint64_t g) { return g == T_sessao; }
int perfil_infantil_ativo(void) { return T_infantil; }
int perfil_infantil(int idx) { return idx == T_perfil ? (int)T_infantil : 0; }
int perfil_ajustes_travados(int idx) { (void)idx; return T_travado; }
int seguro_perfil_ativo(void) { return T_seguro; }
void farol_gosto_atualizado(void) { T_gostoAtualizadoN++; }
void farol_gosto_atualizado_fundo(void) { T_gostoAtualizadoFundoN++; }

const char *i18n(const char *s) { return s ? s : ""; }

int dormiu_suspeita(const char *id, DiarioEntrada *saida) { (void)id; (void)saida; return 0; }

static DiarioEntrada D[128];
static int D_n, D_pf[128];
static DiarioOuvinte D_fn;
static void *D_ctx;
int diario_ouvir(DiarioOuvinte fn, void *ctx) { D_fn = fn; D_ctx = ctx; return 1; }
void diario_parar_de_ouvir(DiarioOuvinte fn, void *ctx) { if (D_fn == fn && D_ctx == ctx) D_fn = NULL; }
int diario_percorrer(int perfil, const DiarioFiltro *f, DiarioVisita cb, void *ctx) {
  int k = 0;
  for (int i = 0; i < D_n; i++) {
    if (D_pf[i] != perfil) continue;
    if (f && f->id && strcmp(f->id, D[i].id)) continue;
    k++;
    if (!cb(&D[i], ctx)) break;
  }
  return k;
}
int diario_carregado(int perfil) { (void)perfil; return 1; }
void diario_separar_id(const char *src, char *id, size_t tam, int *t, int *e) {
  if (t) *t = 0;
  if (e) *e = 0;
  if (tam && src) snprintf(id, tam, "%s", src);
}
int diario_por_titulo(int perfil, const char *id, DiarioEntrada *saida, int max) {
  int n = 0;
  for (int i = 0; i < D_n; i++)
    if (D_pf[i] == perfil && !strcmp(D[i].id, id)) {
      if (saida && n < max) saida[n] = D[i];
      n++;
    }
  return n;
}
int diario_apagar(int perfil, const char *id, int t, int e, long long q) { (void)perfil; (void)id; (void)t; (void)e; (void)q; return 0; }
int diario_episodio(int perfil, const char *id, int t, int e, long long *q) { (void)perfil; (void)id; (void)t; (void)e; (void)q; return 0; }
int diario_ultimo_episodio(int perfil, const char *id, int *t, int *e, long long *q) { (void)perfil; (void)id; (void)t; (void)e; (void)q; return 0; }

static void addDiaryLocal(const char *id) {
  DiarioEntrada e;
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "%s", id);
  e.tipo = DIARIO_FILME;
  e.quando = T_now;
  e.hora = -1;
  D[D_n] = e;
  D_pf[D_n] = T_perfil;
  D_n++;
  if (D_fn) D_fn(T_perfil, DIARIO_EV_NOVA, &e, D_ctx);
}

enum { SIMKL_T1 = 513, SIMKL_T2 = 600, SIMKL_TOTAL = SIMKL_T1 + SIMKL_T2 };
static CatItem C_it[SIMKL_TOTAL];
static int C_n;
static void catReset(void) { C_n = 0; }
static void catAdd(const char *imdb, const char *tipo, long tmdb, const char *gen, const char *tit) {
  CatItem *ci = &C_it[C_n++];
  memset(ci, 0, sizeof *ci);
  snprintf(ci->imdb, sizeof ci->imdb, "%s", imdb);
  snprintf(ci->tipo, sizeof ci->tipo, "%s", tipo);
  snprintf(ci->titulo, sizeof ci->titulo, "%s", tit);
  snprintf(ci->genero, sizeof ci->genero, "%s", gen);
  snprintf(ci->meta, sizeof ci->meta, "2020 · 100 min");
  ci->nota = 82;
  ci->tmdb = tmdb;
}
int cat_n(void) { return C_n; }
const CatItem *cat_item(int i) { return (i >= 0 && i < C_n) ? &C_it[i] : NULL; }
int cat_copiar_item(int idx, CatItem *dst) { if (idx < 0 || idx >= C_n || !dst) return 0; *dst = C_it[idx]; return 1; }
int cat_indice_por_imdb(const char *imdb) {
  for (int i = 0; i < C_n; i++) if (!strcmp(C_it[i].imdb, imdb)) return i;
  return -1;
}
unsigned cat_revisao(void) { return 1; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int k) { (void)i; (void)k; return NULL; }
void salvos_ao_definir(void (*f)(const CatItem *, int)) { (void)f; }
void visto_ao_marcar(VistoOuvinte fn) { (void)fn; }
void prog_ao_retirar(void (*fn)(const char *)) { (void)fn; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }

// Stubs requeridos por senseacao.c
int rede_saude_offline(void) { return 1; }
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *u) {
  (void)parar; (void)u;
  return (RedePararEstado){ NULL, NULL, 0 };
}
int rede_pedir(const RedePedido *req, RedeResposta *res) { (void)req; if (res) memset(res, 0, sizeof *res); return 0; }
void rede_resposta_limpar(RedeResposta *res) { if (res) memset(res, 0, sizeof *res); }
int cacavisto_filme(int indice) { (void)indice; return 0; }
const char *lembrete_canal_de(const CatItem *ci) { (void)ci; return "c"; }
int lembrete_agendar(const char *canal, const char *nome, const char *titulo, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)ini; (void)fim; return 0;
}
int lembrete_cancelar_canal(const char *canal) { (void)canal; return 0; }
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo; return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim; return 1;
}
void agenda_sincronizar_agora(void) {}
void drenaTrab(void) {
  for (int i = 0; i < 400 && farolsinal_teste_trabalho(); i++) {
    farolsinal_passo(1);
    usleep(2000);
  }
}

static int esp(int p, int n, int d) {
  int num = d * 8, den = n + 8;
  return p + (num + (num >= 0 ? den / 2 : -den / 2)) / den;
}

static int pesoGenero(const char *nome) {
  FarolGosto g;
  if (!farolsinal_modelo(&g)) return 0;
  return farolgosto_peso(&g, FG_DIM_GENERO, (int32_t)mapa_hash_nome(nome), (uint16_t)diaNow());
}

static int arquivoExiste(const char *nome) {
  char cam[640];
  struct stat st;
  snprintf(cam, sizeof cam, "%s/%s", T_dir, nome);
  return stat(cam, &st) == 0;
}

static void lerTextoArq(const char *nome, char *dst, size_t cap) {
  char cam[640];
  FILE *f;
  size_t n;
  dst[0] = 0;
  snprintf(cam, sizeof cam, "%s/%s", T_dir, nome);
  f = fopen(cam, "rb");
  if (!f) return;
  n = fread(dst, 1, cap - 1, f);
  dst[n] = 0;
  fclose(f);
}

static void limparPasta(void) {
  DIR *d = opendir(T_dir);
  struct dirent *de;
  char cam[640];
  if (!d) return;
  while ((de = readdir(d)) != NULL) {
    if (de->d_name[0] == '.') continue;
    snprintf(cam, sizeof cam, "%s/%s", T_dir, de->d_name);
    chmod(cam, 0644);
    unlink(cam);
  }
  closedir(d);
}

int sense_teste_ler_lote_simkl(const char *json, FarolNotaSync **notas,
                              char *cursor, size_t cap, int *completo);

static const char simklT1[] = "2026-02-09T23:59:59Z";
static const char simklT2[] = "2026-02-10T00:00:00Z";

static void simklNotasJson(char *json, size_t cap, int ini, int fim) {
  size_t pos = (size_t)snprintf(json, cap, "{\"movies\":[");
  for (int i = ini; i < fim; i++) {
    int n = snprintf(json + pos, cap - pos,
                     "%s{\"rating\":8,\"rated_at\":\"%s\",\"ids\":{\"imdb\":\"%s\",\"tmdb\":%ld}}",
                     i == ini ? "" : ",", i < SIMKL_T1 ? simklT1 : simklT2,
                     C_it[i].imdb, C_it[i].tmdb);
    OK(n > 0 && (size_t)n < cap - pos, "nota cabe no JSON");
    pos += (size_t)n;
  }
  OK(snprintf(json + pos, cap - pos, "]}") == 2 && cap - pos > 2, "fim do JSON");
}

static unsigned sinaisGenero(const FarolGosto *g, const char *nome) {
  int32_t id = (int32_t)mapa_hash_nome(nome);
  for (int i = 0; i < FG_GENERO_N; i++)
    if (g->genero[i].id == id) return g->genero[i].n;
  return 0;
}

static void testarLotesSimkl(const char *modo, int soDramaEmT1) {
  int inclusivo = !strcmp(modo, "inclusivo");
  static char json[128 * SIMKL_TOTAL];
  unsigned char ids[SIMKL_TOTAL] = {0};
  char cursor[48] = "";
  FarolNotaSync *lote = NULL;
  int completo, unicos = 0, repetidos = 0;
  FarolGosto g;

  // Na reprodução da revisão, só as duas pontas de T1 eram Drama.
  for (int i = 0; i < SIMKL_TOTAL; i++) {
    char id[24];
    snprintf(id, sizeof id, "tt%07d", i + 1);
    int drama = i < SIMKL_T1 && (soDramaEmT1 || i == 0 || i == SIMKL_T1 - 1);
    catAdd(id, "movie", i + 1000, drama ? "Drama" : "Acao", "Simkl fixture");
  }
  OK(farolconsent_definir_perfil(1, FAROL_CONSENT_SO_TV), "consent SO_TV");
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_SIMKL, 123, cursor, sizeof cursor, &completo) &&
     !completo && !cursor[0], "sem cursor inicial");

  int dramaAntes = 0, segundoN = 0;
  for (int segundo = 0; segundo < 2; segundo++) {
    simklNotasJson(json, sizeof json, segundo && !inclusivo ? SIMKL_T1 : 0, SIMKL_TOTAL);
    int n = sense_teste_ler_lote_simkl(json, &lote, cursor, sizeof cursor, &completo);
    OK(n >= 0 && completo == segundo && !strcmp(cursor, segundo ? simklT2 : simklT1),
       "cursor avança até a última nota e respeita o corte do lote");
    for (int i = 0; i < n; i++) {
      int id = atoi(lote[i].id + 2) - 1;
      OK(id >= 0 && id < SIMKL_TOTAL, "ID de nota válido");
      if (ids[id]) repetidos++;
      else unicos++;
      ids[id] = 1;
    }
    OK(farolsinal_importar_notas(1, T_sessao, lote, n), "importa lote no Farol");
    free(lote);
    lote = NULL;
    OK(farolsinal_importacao_marcar(1, T_sessao, FSIN_ORIG_SIMKL, 123, cursor, completo),
       "grava cursor de importação");
    OK(farolsinal_importacao_pode(1, FSIN_ORIG_SIMKL, 123, cursor, sizeof cursor, &completo) &&
       completo == segundo && !strcmp(cursor, segundo ? simklT2 : simklT1),
       "cursor persistido e flag de lote completo");
    if (!segundo) {
      OK(n == SIMKL_T1 && unicos == SIMKL_T1, "primeiro lote tem 513 notas únicas");
      dramaAntes = pesoGenero("Drama");
      OK(dramaAntes == (soDramaEmT1 ? FAROL_GOSTO_PESOMAX : 967), "peso Drama após T1");
    } else segundoN = n;
  }
  int dramaDepois = pesoGenero("Drama");
  printf("Simkl %s (%s): Drama %d -> %d, %d/%d IDs únicos, completo=%d\n",
         modo, soDramaEmT1 ? "T1 só Drama" : "fixture da revisão",
         dramaAntes, dramaDepois, unicos, SIMKL_TOTAL, completo);
  fflush(stdout);
  OK(dramaAntes == dramaDepois, "fronteira do cursor não credita Drama de novo");
  OK(repetidos == 0 && segundoN == SIMKL_T2 && unicos == SIMKL_TOTAL,
     "segundo lote entrega apenas as 600 notas novas");
  OK(farolsinal_modelo(&g) && g.titulos == SIMKL_TOTAL &&
     sinaisGenero(&g, "Acao") == (soDramaEmT1 ? SIMKL_T2 : SIMKL_TOTAL - 2) &&
     sinaisGenero(&g, "Drama") == (soDramaEmT1 ? SIMKL_T1 : 2),
     "modelo creditou as 600 novas notas de Ação sem novos créditos de Drama");

  if (!inclusivo) return;
  // Em outra consulta inclusiva, só T2 volta e o importador recebe zero notas.
  simklNotasJson(json, sizeof json, SIMKL_T1, SIMKL_TOTAL);
  int n = sense_teste_ler_lote_simkl(json, &lote, cursor, sizeof cursor, &completo);
  free(lote);
  OK(n == 0 && completo == 1 && !strcmp(cursor, simklT2), "lote final só com notas já cobertas");
  OK(farolsinal_importar_notas(1, T_sessao, NULL, n) &&
     farolsinal_importacao_marcar(1, T_sessao, FSIN_ORIG_SIMKL, 123, cursor, completo),
     "lote vazio ainda permite marcar a importação como completa");
}

int main(int argc, char **argv) {
  const char *tmpdir = getenv("TMPDIR");
  snprintf(T_dir, sizeof T_dir, "%s/nuvio-sense-aq-XXXXXX", (tmpdir && *tmpdir) ? tmpdir : "/tmp");
  OK(mkdtemp(T_dir) != NULL, "mkdtemp");

  farolsinal_relogio(fakeS, fakeMs);
  farolanel_relogio(fakeMs);
  farolsinal_pasta(T_dir);
  farolconsent_pasta(T_dir);
  farolsinal_iniciar();
  senseacao_iniciar();
  drenaTrab();

  if (argc == 3) {
    testarLotesSimkl(argv[1], !strcmp(argv[2], "drama"));
    senseacao_encerrar();
    farolsinal_sair();
    limparPasta();
    rmdir(T_dir);
    return 0;
  }

  // 1. Consentimento pendente mantem importacao pendente; SO_TV e SIM admitem local
  OK(farolconsent_definir_perfil(1, FAROL_CONSENT_NAO_PERGUNTADO), "set consent pendente");
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, NULL, 0, NULL) == 0,
     "consent pendente bloqueia importacao pode");
  OK(farolsinal_trakt_quer() == 0, "consent pendente mantem trakt_quer=0 sem gravar marca");
  {
    FarolNotaSync n1 = { "tt1000001", DIARIO_FILME, 101, 9, 0, T_now, FSIN_ORIG_TRAKT };
    catAdd("tt1000001", "movie", 101, "Acao", "TituloSecreto");
    OK(farolsinal_importar_notas(1, T_sessao, &n1, 1) == 0,
       "consent pendente bloqueia importar_notas");
    OK(!arquivoExiste("sense-importacao-p1.txt"), "sem marca com consent pendente");
  }

  // Infantil, seguro, ajustes travados, recomendar=0 bloqueiam mesmo com consent=SO_TV
  OK(farolconsent_definir_perfil(1, FAROL_CONSENT_SO_TV), "consent SO_TV");
  T_infantil = 1;
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, NULL, 0, NULL) == 0, "infantil bloqueia");
  T_infantil = 0;
  T_seguro = 1;
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, NULL, 0, NULL) == 0, "seguro bloqueia");
  T_seguro = 0;
  farolsinal_definir_recomendar(0);
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, NULL, 0, NULL) == 0, "rec=0 bloqueia");
  farolsinal_definir_recomendar(1);

  {
    int comp = 1;
    char cur[48] = "xxx";
    OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, cur, sizeof cur, &comp) == 1,
       "SO_TV permite importacao local");
    OK(comp == 0 && cur[0] == 0, "inicialmente nao concluido");
    FarolNotaSync ns[2] = {
      { "tt1000001", DIARIO_FILME, 101, 8, 0, T_now, FSIN_ORIG_TRAKT },
      { "tt1000002", DIARIO_FILME, 102, 2, 0, T_now, FSIN_ORIG_TRAKT }
    };
    catAdd("tt1000002", "movie", 102, "Drama", "DramaPrivadoToken");
    OK(farolsinal_importar_notas(1, T_sessao, ns, 2) == 1, "SO_TV importa notas");
    OK(farolsinal_importacao_marcar(1, T_sessao, FSIN_ORIG_TRAKT, 0x1111ULL,
                                    "2026-02-09T16:00:00Z", 1) == 1,
       "grava sense-importacao-p1.txt");
    OK(pesoGenero("Acao") == FG_D_GOSTOU, "nota 8 = +FG_D_GOSTOU");
    OK(pesoGenero("Drama") == FG_D_REPROVOU, "nota 2 = FG_D_REPROVOU");
    char raw[512];
    lerTextoArq("sense-importacao-p1.txt", raw, sizeof raw);
    OK(strncmp(raw, "SI 1\n", 5) == 0, "formato SI 1");
    OK(strstr(raw, "TituloSecreto") == NULL && strstr(raw, "DramaPrivadoToken") == NULL,
       "sem titulo ou token em sense-importacao");
    OK(farolsinal_importacao_pode(1, FSIN_ORIG_TRAKT, 0x1111ULL, cur, sizeof cur, &comp) == 1 &&
       comp == 1 && !strcmp(cur, "2026-02-09T16:00:00Z"),
       "cursor e estado persistidos");
  }

  // 2. Visto + nota, sem dobro com diario, edicao, remocao e conflito entre provedores
  farolsinal_zerar_gosto();
  OK(!arquivoExiste("sense-importacao-p1.txt"), "zerar_gosto remove sense-importacao-p1.txt");
  D_n = 0; catReset();
  catAdd("tt2000001", "movie", 201, "Acao", "Obra Diaria");
  catAdd("tt2000002", "movie", 202, "Crime", "Visto + Nota");
  catAdd("tt2000003", "movie", 203, "Drama", "Conflito");
  addDiaryLocal("tt2000001"); // K_VEZ (+100)
  OK(pesoGenero("Acao") == FG_D_TERMINOU, "diario creditou +100");
  {
    // Reentrega via Simkl de obra ja consumida pelo diario: sem segundo credito
    FarolNotaSync nSimkl = { "tt2000001", DIARIO_FILME, 201, 0, 1, T_now, FSIN_ORIG_SIMKL };
    OK(farolsinal_importar_notas(1, T_sessao, &nSimkl, 1) == 1, "simkl visto dup");
    OK(pesoGenero("Acao") == FG_D_TERMINOU, "diario nao dobra com simkl visto");

    // Visto + nota positiva -> completa ate o maior (+200); remocao da nota deixa +100!
    FarolNotaSync vr[2] = {
      { "tt2000002", DIARIO_FILME, 202, 8, 1, T_now, FSIN_ORIG_SIMKL },
      { "tt2000003", DIARIO_FILME, 203, 9, 0, T_now - 100, FSIN_ORIG_TRAKT }
    };
    OK(farolsinal_importar_notas(1, T_sessao, vr, 2) == 1, "visto+nota e trakt antigo");
    OK(pesoGenero("Crime") == esp(esp(0, 0, FG_D_TERMINOU), 1, FG_D_GOSTOU - FG_D_TERMINOU),
       "visto+nota 8 completa ate o maior sem somar");
    OK(pesoGenero("Drama") == FG_D_GOSTOU, "trakt 9 aplica +200");

    // Remove SOMENTE a nota de tt2000002: visto (+100) continua!
    FarolNotaSync rem = { "tt2000002", DIARIO_FILME, 202, 0, 0, T_now + 10, FSIN_ORIG_SIMKL };
    OK(farolsinal_importar_notas(1, T_sessao, &rem, 1) == 1, "remocao nota");
    OK(pesoGenero("Crime") == FG_D_TERMINOU, "remocao desfaz apenas contribuicao importada da nota");

    // Conflito Simkl MAIS NOVO vence Trakt (9 -> 2)
    FarolNotaSync sNew = { "tt2000003", DIARIO_FILME, 203, 2, 0, T_now, FSIN_ORIG_SIMKL };
    OK(farolsinal_importar_notas(1, T_sessao, &sNew, 1) == 1, "simkl mais novo vence");
    OK(pesoGenero("Drama") == FG_D_REPROVOU, "conflito simkl mais novo vira -200");

    // Conflito MESMO timestamp: Trakt desempata!
    FarolNotaSync tTie = { "tt2000003", DIARIO_FILME, 203, 10, 0, T_now, FSIN_ORIG_TRAKT };
    OK(farolsinal_importar_notas(1, T_sessao, &tTie, 1) == 1, "trakt empate");
    OK(pesoGenero("Drama") == FG_D_GOSTOU, "empate de timestamp favorece Trakt");
  }

  // 3. JSON invalido, fila de pendencias cheia, erro de disco, migracao legacy p2
  farolsinal_zerar_gosto();
  // Simula farol-notas-<hash> antigo: NAO pode presumir perfil 2 ja treinado
  {
    unsigned long long h = 1469598103934665603ULL;
    for (const char *p = sessao_usuario(); *p; p++) { h ^= (unsigned char)*p; h *= 1099511628211ULL; }
    char leg[64], cam[640];
    snprintf(leg, sizeof leg, "farol-notas-%08llx.txt", h & 0xffffffffULL);
    snprintf(cam, sizeof cam, "%s/%s", T_dir, leg);
    FILE *fp = fopen(cam, "w");
    OK(fp != NULL, "cria legado");
    fputs("1 1\n", fp);
    fclose(fp);
    OK(farolsinal_trakt_quer() == 1, "legado nao pula migracao idempotente");
    farolsinal_trakt_notas(1, "[{\"rating\":8,\"movie\":{\"ids\":{\"imdb\":\"tt_m\""); // JSON truncado
    OK(farolsinal_trakt_quer() == 1, "JSON truncado nao marca cursor");
    // Falha de disco no rename (destino ocupado por diretorio nao-vazio -> EISDIR
    // inclusive quando o teste roda como root no container Docker)
    {
      char camImp[640], camHold[660];
      snprintf(camImp, sizeof camImp, "%s/sense-importacao-p1.txt", T_dir);
      snprintf(camHold, sizeof camHold, "%s/segura", camImp);
      unlink(camImp);
      OK(mkdir(camImp, 0755) == 0, "mkdir obstaculo");
      FILE *hf = fopen(camHold, "w");
      OK(hf != NULL, "cria arquivo dentro");
      fputs("x", hf);
      fclose(hf);
      OK(farolsinal_importacao_marcar(1, T_sessao, FSIN_ORIG_TRAKT, 0x1111ULL, "2026-02-09Z", 1) == 0,
         "falha de disco nao confirma cursor");
      unlink(camHold);
      rmdir(camImp);
    }
  }

  // Fila de pendencias cheia (>= 32 sem ficha): retorna 0 para retomar depois
  {
    FarolNotaSync batch[40];
    memset(batch, 0, sizeof batch);
    for (int i = 0; i < 40; i++) {
      snprintf(batch[i].id, sizeof batch[i].id, "tt99%05d", i);
      batch[i].tipo = DIARIO_FILME;
      batch[i].tmdb = 9000 + i;
      batch[i].nota = 9;
      batch[i].quando = T_now;
      batch[i].origem = FSIN_ORIG_TRAKT;
    }
    OK(farolsinal_importar_notas(1, T_sessao, batch, 40) == 0,
       "fila de pendencias cheia devolve 0 (retomavel)");
  }

  // Sessao invalida aborta entrega
  {
    FarolNotaSync nSess = { "tt2000001", DIARIO_FILME, 201, 9, 0, T_now, FSIN_ORIG_TRAKT };
    OK(farolsinal_importar_notas(1, T_sessao + 99, &nSess, 1) == 0,
       "sessao trocada recusa entrega");
  }

  // Esquecer limpa marcadores de todos os perfis
  {
    char cam2[640];
    snprintf(cam2, sizeof cam2, "%s/sense-importacao-p2.txt", T_dir);
    FILE *fp = fopen(cam2, "w");
    OK(fp != NULL, "cria p2");
    fputs("SI 1\no 1 0000000000000001 1 -\n", fp);
    fclose(fp);
    farolsinal_esquecer();
    OK(!arquivoExiste("sense-importacao-p1.txt"), "esquecer limpa p1");
    OK(!arquivoExiste("sense-importacao-p2.txt"), "esquecer limpa p2");
  }

  // 4. Escolha 5 para comecar: insuficiente (<5), multi-pagina, voltar descarta, concluir atomico
  farolsinal_zerar_gosto();
  OK(farolconsent_definir_perfil(1, FAROL_CONSENT_SIM), "consent SIM");
  catReset();
  // Menos de 5 validos (1 channel e 1 sem genero nao contam!)
  catAdd("tt5000001", "movie", 501, "Acao", "E5 1");
  catAdd("tt5000002", "movie", 502, "Acao", "E5 2");
  catAdd("tt5000003", "channels", 503, "Noticias", "Canal Nao Entra");
  catAdd("tt5000004", "movie", 504, "", "Sem Genero Nao Entra");
  senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_ESCOLHA5 });
  {
    SenseResposta r;
    OK(senseacao_estado(&r) == SENSE_EST_PRONTO, "escolha5 pronto");
    OK(senseacao_escolha5_ativo() == 0, "menos de 5 validos nao abre modo escolha5");
    OK(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_TEXTO, "explica insuficiencia");
  }

  // Catalogo adulto com 12 filmes variados (2 paginas de 6)
  catReset();
  const char *gens[12] = {
    "Acao", "Ficcao cientifica", "Drama", "Comedia", "Suspense", "Fantasia",
    "Aventura", "Acao", "Acao", "Acao", "Acao", "Acao"
  };
  for (int i = 0; i < 12; i++) {
    char id[24], tit[32];
    snprintf(id, sizeof id, "tt600%04d", i + 1);
    snprintf(tit, sizeof tit, "Filme E5 %d", i + 1);
    catAdd(id, "movie", 600 + i, gens[i], tit);
  }
  T_gostoAtualizadoN = 0;
  OK(senseacao_pedir("calibrar gosto") != 0, "frase 'calibrar gosto' classificada localmente");
  {
    SenseResposta r;
    OK(senseacao_estado(&r) == SENSE_EST_PRONTO, "escolha5 ativo");
    OK(senseacao_escolha5_ativo() == 1, "controller ativo");
    OK(senseacao_pagina_total() == 2 && senseacao_pagina_atual() == 0, "2 paginas");
    OK(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_ESCOLHA5 && r.blocos[0].nTitulos == 6,
       "pagina 0 tem 6 cartas");

    // Seleciona 3 na pagina 0, troca pagina, preserva rascunho, volta -> descarta!
    OK(senseacao_escolha5_alternar(r.blocos[0].titulos[0].tipo, r.blocos[0].titulos[0].imdb) == 1, "sel 1");
    OK(senseacao_escolha5_alternar(r.blocos[0].titulos[1].tipo, r.blocos[0].titulos[1].imdb) == 1, "sel 2");
    OK(senseacao_escolha5_alternar(r.blocos[0].titulos[2].tipo, r.blocos[0].titulos[2].imdb) == 1, "sel 3");
    OK(senseacao_pagina_mover(1) == 1 && senseacao_pagina_atual() == 1, "move pagina 1");
    OK(senseacao_escolha5_contagem() == 3, "rascunho preservado entre paginas");
    OK(senseacao_escolha5_selecionado(r.blocos[0].titulos[0].tipo, r.blocos[0].titulos[0].imdb) == 1, "item pag 0 segue marcado");
    senseacao_escolha5_descartar();
    OK(senseacao_escolha5_ativo() == 0 && senseacao_escolha5_contagem() == 0, "voltar descarta rascunho");
    FarolGosto g0;
    OK(farolsinal_modelo(&g0) && g0.titulos == 0, "descartar nao gravou no modelo");
  }

  // Seleciona 5 titulos distintos atravessando paginas e conclui atomicamente!
  senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_ESCOLHA5 });
  {
    SenseResposta p0, p1, rf;
    OK(senseacao_estado(&p0) == SENSE_EST_PRONTO && p0.blocos[0].nTitulos == 6, "pag 0");
    OK(senseacao_escolha5_alternar(p0.blocos[0].titulos[0].tipo, p0.blocos[0].titulos[0].imdb) == 1, "p0[0]");
    OK(senseacao_escolha5_alternar(p0.blocos[0].titulos[1].tipo, p0.blocos[0].titulos[1].imdb) == 1, "p0[1]");
    OK(senseacao_escolha5_alternar(p0.blocos[0].titulos[2].tipo, p0.blocos[0].titulos[2].imdb) == 1, "p0[2]");
    OK(senseacao_pagina_mover(1) == 1, "vai pag 1");
    OK(senseacao_estado(&p1) == SENSE_EST_PRONTO && p1.blocos[0].nTitulos == 6, "pag 1");
    OK(senseacao_escolha5_alternar(p1.blocos[0].titulos[0].tipo, p1.blocos[0].titulos[0].imdb) == 1, "p1[0] (Acao)");
    OK(senseacao_escolha5_alternar(p1.blocos[0].titulos[1].tipo, p1.blocos[0].titulos[1].imdb) == 1, "p1[1] (Acao)");
    OK(senseacao_escolha5_contagem() == 5, "5 selecionados");
    OK(senseacao_escolha5_concluir() == 1, "concluir calibra");
    OK(T_gostoAtualizadoN == 1, "farol_gosto_atualizado chamado");
    OK(senseacao_escolha5_ativo() == 0, "modo escolha5 fechou ao concluir");
    FarolGosto gCal;
    OK(farolsinal_modelo(&gCal) && gCal.titulos == 5 && farolrec_nivel(&gCal) >= 1,
       "modelo calibrado saiu do nivel 0");
    OK(senseacao_estado(&rf) == SENSE_EST_PRONTO && rf.nBlocos == 2 &&
       rf.blocos[0].tipo == SENSE_B_ACAO && rf.blocos[1].tipo == SENSE_B_TITULOS &&
       rf.blocos[1].nTitulos >= 5,
       "recomendacoes atualizadas na propria tela");

    // Deduplicacao persistente de calibrar_cinco
    CatItem dup5[5];
    for (int i = 0; i < 5; i++) dup5[i] = C_it[i];
    int pAntes = pesoGenero("Acao");
    OK(farolsinal_calibrar_cinco(1, T_sessao, dup5, 5) == 1, "segunda chamada ok");
    OK(farolsinal_calibrar_cinco(1, T_sessao, dup5, 5) == 1, "terceira chamada deduplica");
    OK(pesoGenero("Acao") > pAntes || pAntes > 0, "peso consolidado e idempotente");
    int pDepois = pesoGenero("Acao");
    OK(farolsinal_calibrar_cinco(1, T_sessao, dup5, 5) == 1 && pesoGenero("Acao") == pDepois,
       "calibrar_cinco idempotente nao dobra");
  }

  // Perfil infantil bloqueia Escolha 5
  T_infantil = 1;
  senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_ESCOLHA5 });
  OK(senseacao_escolha5_ativo() == 0, "infantil bloqueia Escolha 5");
  T_infantil = 0;

  senseacao_encerrar();
  farolsinal_esquecer();
  farolsinal_sair();
  limparPasta();
  rmdir(T_dir);
  printf("sense_aquecimento: core ok\n");
  return 0;
}
