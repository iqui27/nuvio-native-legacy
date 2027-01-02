/* #497: real sync.c must publish progress and Home structure independently.
 * Reuse syncordem.c offline neighbours; do not replace the production cycle. */
#define main syncordem_original_main
#define sessao_rpc fixture_rpc
#define syncprog_aplicar fixture_syncprog_aplicar
#define desc_refazer_continuar fixture_desc_refazer_continuar
#define colfileiras_sincronizar fixture_colfileiras_sincronizar
#define nuvem_freio_ativo fixture_nuvem_freio_ativo
#define addons_definir_lista fixture_addons_definir_lista
/* syncordem.c later gained its own session doubles; this file owns them. */
#define perfis_n fixture_perfis_n
#define perfis_sessao_geracao fixture_perfis_sessao_geracao
#define perfis_sessao_atual fixture_perfis_sessao_atual
#define perfis_sessao_travar fixture_perfis_sessao_travar
#define perfis_sessao_tentar fixture_perfis_sessao_tentar
#define perfis_sessao_destravar fixture_perfis_sessao_destravar
#define sessao_identidade_local_copiar fixture_sessao_identidade_local_copiar
#define sessao_token_copiar fixture_sessao_token_copiar
#define sessao_token_recusado fixture_sessao_token_recusado
#define nuvem_rpc_com fixture_nuvem_rpc_com
#define nuvem_tabela fixture_nuvem_tabela
#define perfis_puxar_sessao fixture_perfis_puxar_sessao
#define syncprog_puxar_sessao fixture_syncprog_puxar_sessao
#define syncprog_empurrar_sessao fixture_syncprog_empurrar_sessao
#define debrid_conta_iniciar fixture_debrid_conta_iniciar
#define debrid_conta_definir fixture_debrid_conta_definir
#define debrid_aplicar_chaves_conta fixture_debrid_aplicar_chaves_conta
#define desc_sessao_preparada fixture_desc_sessao_preparada
#define desc_sessao_passo fixture_desc_sessao_passo
#define ajustes_perfil_padrao fixture_ajustes_perfil_padrao
#define extras_abrir_sessao fixture_extras_abrir_sessao
#define desc_abrir_sessao fixture_desc_abrir_sessao
#include "syncordem.c"
#undef main
#undef sessao_rpc
#undef syncprog_aplicar
#undef desc_refazer_continuar
#undef colfileiras_sincronizar
#undef nuvem_freio_ativo
#undef addons_definir_lista
#undef perfis_n
#undef perfis_sessao_geracao
#undef perfis_sessao_atual
#undef perfis_sessao_travar
#undef perfis_sessao_tentar
#undef perfis_sessao_destravar
#undef sessao_identidade_local_copiar
#undef sessao_token_copiar
#undef sessao_token_recusado
#undef nuvem_rpc_com
#undef nuvem_tabela
#undef perfis_puxar_sessao
#undef syncprog_puxar_sessao
#undef syncprog_empurrar_sessao
#undef debrid_conta_iniciar
#undef debrid_conta_definir
#undef debrid_aplicar_chaves_conta
#undef desc_sessao_preparada
#undef desc_sessao_passo
#undef ajustes_perfil_padrao
#undef extras_abrir_sessao
#undef desc_abrir_sessao
#include "syncprog.h"
#include "perfisessao.h"
#include "debrid.h"
#include <assert.h>
#include <stdatomic.h>
#include <errno.h>
#include <time.h>

static atomic_int progressEntered, progressRelease, credentialsEntered, homeReturned;
static atomic_int pushes, progressApplied, refreshes, structureApplied, addonsApplied, blockSync;
static atomic_uint_fast64_t epoch = 1;
static pthread_mutex_t epochLock;
static NvPerfilSessao mailbox;
static int failProgressThread, pullCount=1;
static atomic_int threadsStarted, perfisPuxados;
static atomic_int listaPerfis = 2;
int perfis_n(void) { return atomic_load(&listaPerfis); }
#ifdef NV_WEBOS
static int testarSaida;
static atomic_int soltarPreso;
static _Thread_local const int *paradaFio;
static atomic_int perfisIniciados, perfisPararam, pontoIniciado, pontoParou, chamadasAposPerfis;
void rede_cancelamento_fio(const int *parando) { paradaFio = parando; }
static void esperarSaida(atomic_int *iniciou, atomic_int *parou) {
  assert(paradaFio);
  atomic_store(iniciou, 1);
  for (int i = 0; i < 3000; i++) {
    if (__atomic_load_n(paradaFio, __ATOMIC_ACQUIRE)) {
      atomic_store(parou, 1);
      return;
    }
    usleep(1000);
  }
  assert(!"shutdown signal did not reach the worker");
}
#endif
int sync_teste_criar(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *u) {
  int n = atomic_fetch_add(&threadsStarted, 1) + 1;
  if (failProgressThread && n == 2) return EAGAIN;
  return pthread_create(t, a, f, u);
}
uint64_t perfis_sessao_geracao(void) { return atomic_load(&epoch); }
int perfis_sessao_atual(uint64_t s) { return s == atomic_load(&epoch); }
int perfis_sessao_travar(uint64_t s) {
  pthread_mutex_lock(&epochLock);
  if (perfis_sessao_atual(s)) return 1;
  pthread_mutex_unlock(&epochLock); return 0;
}
static int ocupado, tentativas;
int perfis_sessao_tentar(uint64_t s) {
  tentativas++;
  return ocupado ? -1 : perfis_sessao_travar(s);
}
void perfis_sessao_destravar(void) { pthread_mutex_unlock(&epochLock); }
static void reopenEpoch(void) {
  pthread_mutex_lock(&epochLock); atomic_fetch_add(&epoch, 1); pthread_mutex_unlock(&epochLock);
}
int sessao_identidade_local_copiar(char *u, size_t nu, char *t, size_t nt) {
  snprintf(u, nu, "%s", sessao_usuario()); snprintf(t, nt, "fixture-token"); return 1;
}
int sessao_token_copiar(char *t, size_t nt) { snprintf(t, nt, "fixture-token"); return 1; }
void sessao_token_recusado(const char *t) { (void)t; }
char *nuvem_rpc_com(const char *n, const char *b, const char *t, int *s) {
  assert(!strcmp(t, "fixture-token"));
  if (!strcmp(n, "sync_pull_provider_credentials")) atomic_store(&credentialsEntered, 1);
  char *r = fixture_rpc(n, b, s);
  if (!strcmp(n, "sync_pull_home_catalog_settings")) atomic_store(&homeReturned, 1);
  return r;
}
char *nuvem_tabela(const char *n, const char *q, const char *t, int *s) {
#ifdef NV_WEBOS
  if (testarSaida) atomic_fetch_add(&chamadasAposPerfis, 1);
#endif
  assert(!strcmp(t, "fixture-token"));
  if (!strcmp(n, "addons")) {
    *s = 200;
    return strdup("[{\"url\":\"https://fixture.invalid/manifest.json\",\"name\":\"Fixture\",\"enabled\":true}]");
  }
  return sessao_tabela(n, q, s);
}
int addons_definir_lista(const AddonRemoto *l, int n) {
  assert(n == 1 && !strcmp(l[0].url, "https://fixture.invalid/manifest.json"));
  atomic_fetch_add(&addonsApplied, 1); return 1;
}
int perfis_puxar_sessao(uint64_t s, const char *u, const char *t) {
#ifdef NV_WEBOS
  if (testarSaida == 2) {   // blocked where the stop flag does not reach (firmware DNS)
    atomic_store(&perfisIniciados, 1);
    while (!atomic_load(&soltarPreso)) usleep(1000);
    atomic_store(&perfisPararam, 1);
    return 0;
  }
  if (testarSaida) {
    esperarSaida(&perfisIniciados, &perfisPararam);
    return 0;
  }
#endif
  (void)u; (void)t;
  atomic_fetch_add(&perfisPuxados, 1);
  return perfis_sessao_atual(s) ? perfis_puxar() : 0;
}
int syncprog_puxar_sessao(int p, uint64_t s) {
  assert(p == 1); atomic_store(&progressEntered, 1);
  while (!atomic_load(&progressRelease)) usleep(1000);
  if (!perfis_sessao_travar(s)) return -1;
  if (pullCount >= 0) mailbox = s;
  perfis_sessao_destravar(); return pullCount;
}
int syncprog_aplicar(int *c) {
  if (c) *c = 0;
  pthread_mutex_lock(&epochLock);
  int n = mailbox && perfis_sessao_atual(mailbox) ? pullCount : 0;
  mailbox = 0;
  pthread_mutex_unlock(&epochLock);
  if (n) atomic_fetch_add(&progressApplied, 1);
  return n;
}
int syncprog_empurrar_sessao(int p, uint64_t s) {
#ifdef NV_WEBOS
  if (testarSaida == 2) {   // blocked where the stop flag does not reach (firmware DNS)
    atomic_store(&pontoIniciado, 1);
    while (!atomic_load(&soltarPreso)) usleep(1000);
    atomic_store(&pontoParou, 1);
    return -1;
  }
  if (testarSaida) {
    esperarSaida(&pontoIniciado, &pontoParou);
    return -1;
  }
#endif
  assert(p == 1 && perfis_sessao_atual(s));
  assert(atomic_load(&progressRelease));
  atomic_fetch_add(&pushes, 1); return 0;
}
void desc_refazer_continuar(void) { atomic_fetch_add(&refreshes, 1); }
void colfileiras_sincronizar(void) { atomic_fetch_add(&structureApplied, 1); }
int nuvem_freio_ativo(void) { return atomic_load(&blockSync); }
void debrid_conta_iniciar(DebridConta *d) { memset(d, 0, sizeof *d); }
void debrid_conta_definir(DebridConta *d, const char *s, const char *k) { (void)d; (void)s; (void)k; }
int debrid_aplicar_chaves_conta(const DebridConta *d, uint64_t s) { (void)d; return perfis_sessao_atual(s); }
void desc_sessao_preparada(void) {}
void desc_sessao_passo(void) {}
void ajustes_perfil_padrao(void) {}
void extras_abrir_sessao(void) {}
void desc_abrir_sessao(void) {}
static void awaitFlag(atomic_int *f) {
  for (int i = 0; !atomic_load(f) && i < 1000; i++) usleep(1000);
  assert(atomic_load(f));
}
int main(int argc, char **argv) {
  pthread_mutexattr_t a; pthread_mutexattr_init(&a);
  pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
  pthread_mutex_init(&epochLock, &a); pthread_mutexattr_destroy(&a);
  setvbuf(stdout, NULL, _IOLBF, 0);
  escolhido = 1; ativo = 1;
#ifdef NV_WEBOS
  if (argc > 1 && !strcmp(argv[1], "stuck")) {
    struct timespec t0, t1;
    testarSaida = 2;
    sync_iniciar();
    awaitFlag(&perfisIniciados);
    sync_sujar_progresso();
    awaitFlag(&pontoIniciado);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    sync_parar_fundo();
    sync_encerrar();
    clock_gettime(CLOCK_MONOTONIC, &t1);
    long ms = (t1.tv_sec - t0.tv_sec) * 1000L + (t1.tv_nsec - t0.tv_nsec) / 1000000L;
    // one bounded wait for the two workers together, not one per worker or per call
    assert(sync_saida_abandonou() == 3 && !atomic_load(&perfisPararam) && !atomic_load(&pontoParou) &&
           ms >= SY_SAIDA_ESPERA_MS - 50 && ms < SY_SAIDA_ESPERA_MS + 400);
    printf("sync_shutdown: both workers blocked past the stop flag are left behind after %ld ms\n", ms);
    fflush(NULL);
    _exit(0);   // as coreguarda_sair: nothing torn down under the live worker
  }
  if (argc > 1 && !strcmp(argv[1], "shutdown")) {
    atomic_store(&progressRelease, 1);
    sync_iniciar();
    for (int i = 0; !sync_perfil_pronto() && i < 500; i++) quadros(1);
    assert(sync_perfil_pronto() && atomic_load(&addonsApplied) == 1);
    int fiosAntes = atomic_load(&threadsStarted);
    testarSaida = 1;
    sync_iniciar();
    awaitFlag(&perfisIniciados);
    sync_sujar_progresso();
    awaitFlag(&pontoIniciado);
    // the account worker stops first; the progress upload survives the teardown
    sync_parar_fundo();
    assert(atomic_load(&perfisPararam) && !atomic_load(&pontoParou));
    sync_escoar_progresso(40);
    assert(!atomic_load(&pontoParou));
    sync_encerrar();
    assert(atomic_load(&pontoParou));
    sync_encerrar();
    sync_iniciar();
    sync_sujar_progresso();
    assert(atomic_load(&threadsStarted) == fiosAntes + 2 && !atomic_load(&chamadasAposPerfis));
    puts("sync_shutdown: normal sync applied, both workers drained and new work blocked");
    return 0;
  }
#endif
  if (argc > 1 && !strncmp(argv[1], "perfis-", 7)) {
    // PR #1102 R2: «Tentar novamente» da escolha de perfil com o primeiro fio
    // ainda no ar e a lista vazia. O pedido nao pode morrer com esse fio.
    int chegaram = !strcmp(argv[1], "perfis-chegaram");
    atomic_store(&listaPerfis, 0);
    sync_iniciar(); awaitFlag(&progressEntered);
    assert(atomic_load(&perfisPuxados) == 1);
    sync_iniciar();
    if (chegaram) atomic_store(&listaPerfis, 2);
    atomic_store(&progressRelease, 1);
    ateTerminar();
    quadros(20);
    assert(atomic_load(&perfisPuxados) == (chegaram ? 1 : 2));
    assert(sync_estado() != SYNC_RODANDO);
    puts(chegaram ? "PASS: profiles arrived during the first worker: no second fetch"
                  : "PASS: retry during the first worker starts exactly one more fetch");
    return 0;
  }
  int stale = argc > 1 && !strcmp(argv[1], "stale");
  int empty = argc > 1 && !strcmp(argv[1], "empty");
  int failed = argc > 1 && !strcmp(argv[1], "failed");
  int warm = argc > 1 && !strcmp(argv[1], "warm");
  int backoff = argc > 1 && !strcmp(argv[1], "backoff");
  pullCount = failed ? -1 : empty ? 0 : 1;
  if (backoff) {
    atomic_store(&blockSync, 1);
    sync_iniciar(); quadros(3);
    assert(!atomic_load(&threadsStarted) && !atomic_load(&progressEntered));
    assert(!sync_home_fontes_prontas());
    atomic_store(&blockSync, 0);
  }
  failProgressThread = argc > 1 && !strcmp(argv[1], "thread-failure");
  sync_iniciar(); awaitFlag(&progressEntered);
  if (failProgressThread) {
    assert(!atomic_load(&credentialsEntered));
    atomic_store(&progressRelease, 1);
  } else {
    awaitFlag(&homeReturned);
    assert(atomic_load(&credentialsEntered));
    assert(!atomic_load(&pushes));
    assert(!sync_perfil_pronto());
    // The network completing does not itself make profile sources visible.
    assert(!sync_home_fontes_prontas());
    assert(!atomic_load(&addonsApplied) && !atomic_load(&structureApplied));
    ocupado = 1;
    for (int i = 0; tentativas < 3 && i < 200; i++) quadros(1);
    assert(tentativas >= 3 && !sync_home_fontes_prontas() && !atomic_load(&structureApplied));
    ocupado = 0;
    if (stale) {
      reopenEpoch(); ativo = 2;
      reopenEpoch(); ativo = 1;
      sync_abrir_sessao(1);
      for (int i = 0; i < 10; i++) quadros(1);
      assert(!sync_home_fontes_prontas());
      assert(!atomic_load(&structureApplied) && !atomic_load(&progressApplied));
      atomic_store(&blockSync, 1);
    } else {
      for (int i = 0; !sync_home_fontes_prontas() && i < 200; i++) quadros(1);
      assert(sync_home_fontes_prontas());
      assert(!sync_perfil_pronto());
      assert(atomic_load(&addonsApplied) == 1);
      assert(atomic_load(&structureApplied) == 1);
      assert(colDoOutro == 1);
      assert(!atomic_load(&progressApplied) && !atomic_load(&pushes));
      assert(!strcmp(catordem_chave(0), "cinemeta_series_top"));
      puts("PASS: account order and collections applied while progress remains blocked");
    }
    atomic_store(&progressRelease, 1);
  }
  ateTerminar();
  if (stale) {
    assert(!atomic_load(&progressApplied) && !atomic_load(&structureApplied));
    assert(!atomic_load(&refreshes) && !atomic_load(&pushes));
    assert(!sync_home_fontes_prontas());
    puts("PASS: A -> B -> A rejects stale progress and structural readiness");
  } else {
    assert(sync_perfil_pronto());
    assert(atomic_load(&progressApplied) == (!empty&&!failed) && atomic_load(&refreshes) == (!empty&&!failed));
    assert(atomic_load(&pushes) == 1 && atomic_load(&structureApplied) == 1);
    assert(sync_home_fontes_prontas());
    if (!failProgressThread) assert(colDoOutro == 1);
    puts(failProgressThread ? "PASS: progress-thread creation failure preserves serial correctness" : "PASS: progress applied once, joined before pushes, structure consumed once");
    if (warm) {
      atomic_store(&progressEntered,0); atomic_store(&progressRelease,0);
      atomic_store(&homeReturned,0); sync_iniciar(); awaitFlag(&progressEntered);
      assert(sync_home_fontes_prontas() && !sync_perfil_pronto());
      awaitFlag(&homeReturned);
      for(int i=0;i<100 && atomic_load(&structureApplied)<2;i++)quadros(1);
      assert(atomic_load(&structureApplied)==2 && atomic_load(&progressApplied)==1);
      atomic_store(&progressRelease,1); ateTerminar();
      assert(sync_home_fontes_prontas() && sync_perfil_pronto());
      assert(atomic_load(&progressApplied)==2 && atomic_load(&refreshes)==2);
      assert(atomic_load(&structureApplied)==2 && atomic_load(&pushes)==2);
      puts("PASS: warm refresh keeps ready Home while its new progress remains blocked");
    }
    if(empty||failed)puts("PASS: empty/failed progress does not suppress Home or trigger a false refresh");
    if(backoff)puts("PASS: account backoff creates no worker and recovers on the next allowed cycle");
  }
  return 0;
}
