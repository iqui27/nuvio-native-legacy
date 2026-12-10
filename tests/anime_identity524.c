#define _POSIX_C_SOURCE 200809L
#include "ajustes.h"
#include "catalogo.h"
#include "contalib.h"
#include "corviva.h"
#include "dados.h"
#include "descoberta.h"
#include "diario.h"
#include "diariofontes.h"
#include "diarionomes.h"
#include "diarioperfil.h"
#include "dormiu.h"
#include "farolsinal.h"
#include "idioma.h"
#include "nuvem.h"
#include "perfis.h"
#include "progresso.h"
#include "sessao.h"
#include "syncprog.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static char fakeDadosDir[512];
static int fakePerfil = 1;
static long long fakeRelogioMs = 1757000300000LL;
static const char *fakePullJson = NULL;

static long long testRelogio(void) { return fakeRelogioMs; }

const char *dados_dir(void) { return fakeDadosDir; }

const char *dados_cliente_id(void) { return "client-524"; }

static int caminhoSeguro(const char *nome, char *dst, size_t n) {
  if (!nome || !*nome || strstr(nome, "..")) return 0;
  return snprintf(dst, n, "%s/%s", fakeDadosDir, nome) < (int)n;
}

char *dados_ler_bytes(const char *nome, size_t *tam, DadosLerEstado *estado) {
  char path[600];
  FILE *f;
  long sz;
  char *buf;
  size_t nr;
  if (tam) *tam = 0;
  if (estado) *estado = DADOS_LER_AUSENTE;
  if (!caminhoSeguro(nome, path, sizeof path)) return NULL;
  f = fopen(path, "rb");
  if (!f) {
    if (estado) *estado = errno == ENOENT ? DADOS_LER_AUSENTE : DADOS_LER_ERRO;
    return NULL;
  }
  if (fseek(f, 0, SEEK_END) != 0 || (sz = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
    fclose(f);
    if (estado) *estado = DADOS_LER_ERRO;
    return NULL;
  }
  buf = malloc((size_t)sz + 1);
  if (!buf) {
    fclose(f);
    if (estado) *estado = DADOS_LER_ERRO;
    return NULL;
  }
  nr = sz > 0 ? fread(buf, 1, (size_t)sz, f) : 0;
  fclose(f);
  buf[nr] = 0;
  if (tam) *tam = nr;
  if (estado) *estado = DADOS_LER_OK;
  return buf;
}

char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  return dados_ler_bytes(nome, NULL, estado);
}

char *dados_ler(const char *nome) {
  DadosLerEstado est = DADOS_LER_AUSENTE;
  return dados_ler_bytes(nome, NULL, &est);
}

int dados_gravar(const char *nome, const char *conteudo) {
  char path[600];
  FILE *f;
  size_t len;
  if (!conteudo || !caminhoSeguro(nome, path, sizeof path)) return 0;
  {
    char *sl = strrchr(path, '/');
    if (sl && sl > path + strlen(fakeDadosDir)) {
      *sl = 0;
      mkdir(path, 0700);
      *sl = '/';
    }
  }
  f = fopen(path, "wb");
  if (!f) return 0;
  len = strlen(conteudo);
  if (len > 0 && fwrite(conteudo, 1, len, f) != len) {
    fclose(f);
    return 0;
  }
  fclose(f);
  return 1;
}

int dados_apagar(const char *nome) {
  char path[600];
  if (!caminhoSeguro(nome, path, sizeof path)) return 0;
  return remove(path) == 0 || errno == ENOENT;
}

int perfis_ativo(void) { return fakePerfil; }
const char *i18n(const char *s) { return s; }
int ajustes_fonte_biblioteca(void) { return 0; }
int contalib_n(void) { return 0; }
const ContaLibItem *contalib_item(int i) { (void)i; return NULL; }
int contalib_n_vistos(void) { return 0; }
const ContaVisto *contalib_visto(int i) { (void)i; return NULL; }
unsigned contalib_vistos_revisao(void) { return 0; }
int corviva_cena_paleta(CorvivaPaleta *p) { (void)p; return 0; }
const char *desc_genero_pt(const char *g) { return g; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
void dormiu_player_passo(const char *id, char tipo, int t, int e, double pos,
                         double dur, int tocando, int concluiu, float dt) {
  (void)id; (void)tipo; (void)t; (void)e; (void)pos; (void)dur;
  (void)tocando; (void)concluiu; (void)dt;
}
void dormiu_player_saiu(double pos, double dur, int concluiu) {
  (void)pos; (void)dur; (void)concluiu;
}
void farolsinal_saida(const char *id, char tipo, int temporada, int episodio,
                      long tmdb, double posSeg, double durSeg, int concluiu) {
  (void)id; (void)tipo; (void)temporada; (void)episodio;
  (void)tmdb; (void)posSeg; (void)durSeg; (void)concluiu;
}
const char *sessao_usuario(void) { return "user-524"; }
int sessao_token_copiar(char *dst, size_t n) {
  if (!dst || !n) return 0;
  snprintf(dst, n, "tok-524");
  return 1;
}
int sessao_identidade_local_copiar(char *usuario, size_t nu, char *jwt, size_t nj) {
  if (usuario && nu) snprintf(usuario, nu, "user-524");
  if (jwt && nj) snprintf(jwt, nj, "tok-524");
  return 1;
}
void sessao_token_recusado(const char *tok) { (void)tok; }
char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  (void)corpoJson;
  if (funcao && !strcmp(funcao, "sync_pull_watch_progress") && fakePullJson) {
    if (status) *status = 200;
    return strdup(fakePullJson);
  }
  if (status) *status = 500;
  return NULL;
}
char *nuvem_rpc_com(const char *funcao, const char *corpoJson,
                    const char *bearer, int *status) {
  (void)corpoJson; (void)bearer;
  if (funcao && !strcmp(funcao, "sync_pull_watch_progress") && fakePullJson) {
    if (status) *status = 200;
    return strdup(fakePullJson);
  }
  if (status) *status = 500;
  return NULL;
}

static long long em(int a, int m, int d, int h) {
  struct tm t;
  memset(&t, 0, sizeof t);
  t.tm_year = a - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = h;
  t.tm_isdst = -1;
  return (long long)mktime(&t);
}

static CatItem makeItem(const char *id, const char *tipo, const char *titulo,
                        const char *meta, const char *poster, int nTemp) {
  CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "%s", id);
  snprintf(ci.tipo, sizeof ci.tipo, "%s", tipo);
  snprintf(ci.titulo, sizeof ci.titulo, "%s", titulo);
  if (meta) snprintf(ci.meta, sizeof ci.meta, "%s", meta);
  if (poster) snprintf(ci.poster, sizeof ci.poster, "%s", poster);
  ci.nTemporadas = nTemp;
  return ci;
}

static void limparDir(const char *dir) {
  DIR *d = opendir(dir);
  struct dirent *e;
  if (!d) return;
  while ((e = readdir(d)) != NULL) {
    char p[600];
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
    snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
    remove(p);
  }
  closedir(d);
  rmdir(dir);
}

static void testarCatCopiarPorId(void) {
  CatItem v[2];
  CatItem out;
  v[0] = makeItem("tt9054364", "movie", "Chasing Mavericks", "2012",
                  "https://fixture.invalid/chasing.jpg", 0);
  v[1] = makeItem("tt9054364", "anime", "That Time I Got Reincarnated as a Slime",
                  "2018 · 2 temporadas", "https://fixture.invalid/slime.jpg", 2);
  cat_definir_tudo(v, 2, NULL, 0);

  memset(&out, 0, sizeof out);
  assert(cat_copiar_por_id("tt9054364", "movie", &out) == 1);
  assert(!strcmp(out.tipo, "movie") && !strcmp(out.titulo, "Chasing Mavericks"));

  memset(&out, 0, sizeof out);
  assert(cat_copiar_por_id("tt9054364", "anime", &out) == 1);
  assert(!strcmp(out.tipo, "anime") &&
         !strcmp(out.titulo, "That Time I Got Reincarnated as a Slime"));

  /* Uncertain "anime" must not match a confirmed movie or series copy. */
  memset(&out, 0, sizeof out);
  assert(cat_copiar_por_id("tt9054364", "series", &out) == 0);

  /* Confirmed aliases ("show" <-> "series") still match via espelhoMesmoTipo. */
  {
    CatItem s[2];
    s[0] = v[0];
    s[1] = makeItem("tt9054364", "series", "That Time I Got Reincarnated as a Slime",
                    "2018 · 2 temporadas", "https://fixture.invalid/slime.jpg", 2);
    cat_definir_tudo(s, 2, NULL, 0);
    memset(&out, 0, sizeof out);
    assert(cat_copiar_por_id("tt9054364", "show", &out) == 1);
    assert(!strcmp(out.tipo, "series") &&
           !strcmp(out.titulo, "That Time I Got Reincarnated as a Slime"));
    assert(cat_copiar_por_id("tt9054364", "anime", &out) == 0);
  }

  /* Movie-only catalog must never satisfy an uncertain/anime lookup. */
  cat_definir_tudo(&v[0], 1, NULL, 0);
  assert(cat_copiar_por_id("tt9054364", "anime", &out) == 0);
  assert(cat_copiar_por_id("tt9054364", "series", &out) == 0);

  /* Anime-only catalog must never satisfy a movie lookup. */
  cat_definir_tudo(&v[1], 1, NULL, 0);
  assert(cat_copiar_por_id("tt9054364", "movie", &out) == 0);
  puts("PASS cat_copiar_por_id anime/movie isolation");
}

static void testarSyncprogAplicar(void) {
  CatItem v[2];
  int casaram = -1;
  ProgRegistro reg;
  prog_definir_relogio(testRelogio);
  prog_esquecer_tudo();
  prog_invalidar();
  syncprog_esquecer();

  /* Movie + series collision */
  v[0] = makeItem("tt9054364", "movie", "Chasing Mavericks", "2012", "", 0);
  v[1] = makeItem("tt9054364", "series", "That Time I Got Reincarnated as a Slime", "2018", "", 2);
  cat_definir_tudo(v, 2, NULL, 0);

  fakePullJson =
    "[{\"content_id\":\"tt9054364\",\"content_type\":\"series\","
    "\"season\":1,\"episode\":2,\"position\":120000,\"duration\":1440000,"
    "\"last_watched\":1757000100000}]";
  assert(syncprog_puxar() == 1);
  assert(syncprog_aplicar(&casaram) == 1 && casaram == 1);
  assert(cat_item(1)->progresso > 0 && cat_item(1)->temporada == 1 && cat_item(1)->episodio == 2);
  assert(cat_item(0)->progresso == 0 && cat_item(0)->temporada == 0 && cat_item(0)->episodio == 0);
  assert(prog_por_chave("tt9054364_s1e2", &reg) == 1 && reg.posSeg == 120);

  /* Movie pull updates [0] without touching series [1] */
  fakePullJson =
    "[{\"content_id\":\"tt9054364\",\"content_type\":\"movie\","
    "\"position\":240000,\"duration\":6000000,\"last_watched\":1757000200000}]";
  assert(syncprog_puxar() == 1);
  casaram = -1;
  assert(syncprog_aplicar(&casaram) == 1 && casaram == 1);
  assert(cat_item(0)->progresso > 0 && cat_item(0)->temporada == 0 && cat_item(0)->episodio == 0);
  assert(cat_item(1)->temporada == 1 && cat_item(1)->episodio == 2);

  /* Movie + uncertain "anime" copy: series pull must never contaminate movie [0] */
  prog_esquecer_tudo();
  prog_invalidar();
  v[0] = makeItem("tt9054364", "movie", "Chasing Mavericks", "2012", "", 0);
  v[1] = makeItem("tt9054364", "anime", "That Time I Got Reincarnated as a Slime", "2018", "", 2);
  cat_definir_tudo(v, 2, NULL, 0);

  fakePullJson =
    "[{\"content_id\":\"tt9054364\",\"content_type\":\"series\","
    "\"season\":1,\"episode\":3,\"position\":180000,\"duration\":1440000,"
    "\"last_watched\":1757000150000}]";
  assert(syncprog_puxar() == 1);
  casaram = -1;
  assert(syncprog_aplicar(&casaram) == 1 && casaram == 0);
  assert(cat_item(0)->progresso == 0 && cat_item(1)->progresso == 0);
  assert(prog_por_chave("tt9054364_s1e3", &reg) == 1 && reg.posSeg == 180);
  puts("PASS syncprog_aplicar real catalog collision isolation");
}

static void testarDiarioEStats(const char *selfExe) {
  char tit[160] = "", pos[512] = "";
  int ano = 0;
  CatItem animeCi = makeItem("tt9054364", "anime", "That Time I Got Reincarnated as a Slime",
                             "2018 · 2 temporadas", "https://fixture.invalid/slime.jpg", 2);
  CatItem movieCi = makeItem("tt9054364", "movie", "Chasing Mavericks",
                             "2012", "https://fixture.invalid/chasing.jpg", 0);
  CatItem showCi = makeItem("tt9054364", "show", "That Time I Got Reincarnated as a Slime",
                            "2018", "https://fixture.invalid/slime.jpg", 2);

  diario_dono("acct524");
  diariofontes_nome(&animeCi);
  diariofontes_nome(&movieCi);

  assert(diario_nome_tipo("tt9054364", DIARIO_SERIE, tit, sizeof tit, &ano, pos, sizeof pos) == 1);
  assert(!strcmp(tit, "That Time I Got Reincarnated as a Slime") && ano == 2018 &&
         !strcmp(pos, "https://fixture.invalid/slime.jpg"));
  assert(diario_nome_tipo("tt9054364", DIARIO_FILME, tit, sizeof tit, &ano, pos, sizeof pos) == 1);
  assert(!strcmp(tit, "Chasing Mavericks") && ano == 2012 &&
         !strcmp(pos, "https://fixture.invalid/chasing.jpg"));

  /* Manual mark with explicit 'm' records DIARIO_FILME without leaking to DIARIO_SERIE */
  diariofontes_marcar_manual("tt9054365", "m", 0, 0, "Only Manual Movie", 2012,
                             "https://fixture.invalid/chasing.jpg");
  assert(diario_nome_tipo("tt9054365", DIARIO_FILME, tit, sizeof tit, NULL, NULL, 0) == 1);
  assert(!strcmp(tit, "Only Manual Movie"));
  assert(diario_nome_tipo("tt9054365", DIARIO_SERIE, tit, sizeof tit, NULL, NULL, 0) == 0);

  /* Cross-profile colliding Stats & active-day isolation on Oct 6, 2026 */
  {
    DiarioEntrada emSer, emMov;
    PerfilDados pd1, pd2;
    PerfilDiaAtivo dias[31];
    long long agora = em(2026, 10, 6, 23);
    int nd, achou1 = 0, achou2 = 0;

    memset(&emSer, 0, sizeof emSer);
    snprintf(emSer.id, sizeof emSer.id, "tt9054364");
    emSer.tipo = DIARIO_SERIE; emSer.temporada = 1; emSer.episodio = 1;
    emSer.origem = DIARIO_ORIG_PLAYER;
    emSer.quando = em(2026, 10, 6, 22); emSer.seg = 1400; emSer.durSeg = 1440; emSer.hora = -1;
    assert(diario_adicionar(1, &emSer) == 1);

    memset(&emMov, 0, sizeof emMov);
    snprintf(emMov.id, sizeof emMov.id, "tt9054364");
    emMov.tipo = DIARIO_FILME; emMov.origem = DIARIO_ORIG_PLAYER;
    emMov.quando = em(2026, 10, 6, 20); emMov.seg = 6000; emMov.durSeg = 6200; emMov.hora = -1;
    assert(diario_adicionar(2, &emMov) == 1);

    memset(&pd1, 0, sizeof pd1);
    assert(diario_perfil_dados(1, &pd1, agora) == 1);
    assert(pd1.episodios == 1 && pd1.filmes == 0 && pd1.nDestaques == 1);
    assert(!strcmp(pd1.destaques[0].titulo, "That Time I Got Reincarnated as a Slime"));
    assert(!strcmp(pd1.destaques[0].poster, "https://fixture.invalid/slime.jpg"));
    nd = diario_perfil_dias_ativos(1, 2026, 10, dias, 31);
    for (int i = 0; i < nd; i++) {
      if (dias[i].dia == 6) {
        assert(dias[i].nTitulos == 1 &&
               strstr(dias[i].resumo, "That Time I Got Reincarnated as a Slime") != NULL);
        achou1 = 1;
      }
    }
    assert(achou1);

    memset(&pd2, 0, sizeof pd2);
    assert(diario_perfil_dados(2, &pd2, agora) == 1);
    assert(pd2.filmes == 1 && pd2.episodios == 0 && pd2.nDestaques == 1);
    assert(!strcmp(pd2.destaques[0].titulo, "Chasing Mavericks"));
    assert(!strcmp(pd2.destaques[0].poster, "https://fixture.invalid/chasing.jpg"));
    nd = diario_perfil_dias_ativos(2, 2026, 10, dias, 31);
    for (int i = 0; i < nd; i++) {
      if (dias[i].dia == 6) {
        assert(dias[i].nTitulos == 1 &&
               strstr(dias[i].resumo, "Chasing Mavericks") != NULL);
        achou2 = 1;
      }
    }
    assert(achou2);
  }

  /* Player step: typed classification & P.tipo != tipo reset across colliding id */
  {
    DiarioEntrada ent;
    int antes1 = diario_n(1), antes2 = diario_n(2);
    CatItem animePlayCi = makeItem("tt9054366", "anime", "Slime Spin",
                                   "2021", "https://fixture.invalid/spin.jpg", 1);

    fakePerfil = 1;
    diariofontes_player_passo(&showCi, 1, 4, 1320.0, 1440.0, 1, 1, 1.0f);
    assert(diario_n(1) == antes1 + 1);
    assert(diario_entrada(1, diario_n(1) - 1, &ent) == 1);
    assert(ent.tipo == DIARIO_SERIE && ent.temporada == 1 && ent.episodio == 4);

    /* Switch active profile without player_saiu: P.tipo != tipo must reset P. */
    fakePerfil = 2;
    diariofontes_player_passo(&movieCi, 0, 0, 5800.0, 6000.0, 1, 1, 1.0f);
    diariofontes_player_saiu(5800.0, 6000.0, 1);
    assert(diario_n(2) == antes2 + 1);
    assert(diario_entrada(2, diario_n(2) - 1, &ent) == 1);
    assert(ent.tipo == DIARIO_FILME && ent.temporada == 0 && ent.episodio == 0);

    /* "anime" CatItem with t=1, e=2 classifies as DIARIO_SERIE and caches under SERIE only. */
    fakePerfil = 1;
    antes1 = diario_n(1);
    diariofontes_player_passo(&animePlayCi, 1, 2, 1320.0, 1440.0, 1, 1, 1.0f);
    diariofontes_player_saiu(1320.0, 1440.0, 1);
    assert(diario_n(1) == antes1 + 1);
    assert(diario_entrada(1, diario_n(1) - 1, &ent) == 1);
    assert(ent.tipo == DIARIO_SERIE && ent.temporada == 1 && ent.episodio == 2);
    assert(diario_nome_tipo("tt9054366", DIARIO_SERIE, tit, sizeof tit, NULL, NULL, 0) == 1);
    assert(!strcmp(tit, "Slime Spin"));
    assert(diario_nome_tipo("tt9054366", DIARIO_FILME, tit, sizeof tit, NULL, NULL, 0) == 0);
  }

  /* Flush typed names + append legacy 4-col line and verify fresh-process reload */
  diario_nome_definir_tipo("tt999111", DIARIO_FILME, "Only Movie", 2020, "");
  diario_gravar_agora();
  {
    char path[600];
    FILE *f;
    snprintf(path, sizeof path, "%s/diario-nomes.txt", fakeDadosDir);
    f = fopen(path, "ab");
    assert(f != NULL);
    fputs("tt888000\tLegacy Anime\t2020\thttps://fixture.invalid/leg.jpg\n", f);
    fclose(f);
  }

  pid_t pid = fork();
  assert(pid >= 0);
  if (pid == 0) {
    char *const args[] = {(char *)selfExe, (char *)"reload", fakeDadosDir, NULL};
    execv(selfExe, args);
    _exit(127);
  }
  int status = 0;
  assert(waitpid(pid, &status, 0) == pid);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  puts("PASS diario + diarionomes + diariofontes + diarioperfil + disk reload");
}

static int verificarReload(const char *dir) {
  char tit[160] = "", pos[512] = "";
  int ano = 0;
  snprintf(fakeDadosDir, sizeof fakeDadosDir, "%s", dir);
  assert(!diario_nomes_lido());

  assert(diario_nome_tipo("tt9054364", DIARIO_SERIE, tit, sizeof tit, &ano, pos, sizeof pos) == 1);
  assert(!strcmp(tit, "That Time I Got Reincarnated as a Slime") && ano == 2018 &&
         !strcmp(pos, "https://fixture.invalid/slime.jpg"));
  assert(diario_nomes_lido());

  assert(diario_nome_tipo("tt9054364", DIARIO_FILME, tit, sizeof tit, &ano, pos, sizeof pos) == 1);
  assert(!strcmp(tit, "Chasing Mavericks") && ano == 2012 &&
         !strcmp(pos, "https://fixture.invalid/chasing.jpg"));

  /* Legacy 4-col untyped entry matches typed DIARIO_SERIE and untyped lookup */
  assert(diario_nome_tipo("tt888000", DIARIO_SERIE, tit, sizeof tit, &ano, pos, sizeof pos) == 1);
  assert(!strcmp(tit, "Legacy Anime") && ano == 2020 &&
         !strcmp(pos, "https://fixture.invalid/leg.jpg"));
  assert(diario_nome("tt888000", tit, sizeof tit, &ano, NULL, 0) == 1);
  assert(!strcmp(tit, "Legacy Anime") && ano == 2020);

  /* Movie-only typed entry does not leak to DIARIO_SERIE */
  assert(diario_nome_tipo("tt999111", DIARIO_FILME, tit, sizeof tit, &ano, NULL, 0) == 1);
  assert(!strcmp(tit, "Only Movie") && ano == 2020);
  assert(diario_nome_tipo("tt999111", DIARIO_SERIE, tit, sizeof tit, NULL, NULL, 0) == 0);
  puts("PASS reload 5-col typed + 4-col legacy disk round-trip");
  return 0;
}

int main(int argc, char **argv) {
  if (argc >= 3 && !strcmp(argv[1], "reload")) return verificarReload(argv[2]);
  char tmpl[] = "/tmp/nuvio-anime524-dir.XXXXXX";
  char *dir = mkdtemp(tmpl);
  assert(dir != NULL);
  snprintf(fakeDadosDir, sizeof fakeDadosDir, "%s", dir);
  testarCatCopiarPorId();
  testarSyncprogAplicar();
  testarDiarioEStats(argv[0]);
  limparDir(fakeDadosDir);
  puts("anime_identity524: tudo ok");
  return 0;
}
