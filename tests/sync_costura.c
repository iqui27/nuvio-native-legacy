// A COSTURA DO BLOB DE AJUSTES NAO SEGURA A SESSAO.
//
// Medido na TCL em 23/12 (15:40:07): quadro de 240 ms com a Home na frente logo
// depois de sair do player. O fio do sync costurava os ajustes desta TV no blob
// da conta (675 KB, uns 40 arquivos lidos) com a trava da sessao tomada, e a
// fileira Sense da Home pede essa trava uma vez por minuto, no desenho.
//
// E a procura de ajuste mudado (os mesmos arquivos) rodava no desenho, dentro de
// sync_iniciar, no quadro em que o player fecha. Agora e do fio do ciclo.
//
// Aqui o sync.c e o de verdade; a costura dublada para no meio ate o teste
// mandar seguir, e nesse intervalo o "desenho" (o fio principal) tenta a trava,
// troca de perfil ou solta a base. Rede, disco e o resto: syncordem.c.
#define main syncordem_main
#define sessao_rpc so_rpc
#define nuvem_rpc_com so_nuvem_rpc_com
#define perfis_sessao_geracao so_geracao
#define perfis_sessao_atual so_atual
#define perfis_sessao_travar so_travar
#define perfis_sessao_tentar so_tentar
#define perfis_sessao_destravar so_destravar
#define ajustes_mesclar_blob so_mesclar
#define rewatch_sujo so_rw_sujo
#define rewatch_blob_costurar so_rw_costurar
#include "syncordem.c"
#undef main
#undef sessao_rpc
#undef nuvem_rpc_com
#undef perfis_sessao_geracao
#undef perfis_sessao_atual
#undef perfis_sessao_travar
#undef perfis_sessao_tentar
#undef perfis_sessao_destravar
#undef ajustes_mesclar_blob
#undef rewatch_sujo
#undef rewatch_blob_costurar

// A trava e a geracao como em perfis.c (recursiva; a geracao so sobe com ela).
static pthread_mutex_t sessao;
static uint64_t geracao = 1;
uint64_t perfis_sessao_geracao(void) { return __atomic_load_n(&geracao, __ATOMIC_ACQUIRE); }
int perfis_sessao_atual(uint64_t g) { return g == perfis_sessao_geracao(); }
int perfis_sessao_travar(uint64_t g) {
  pthread_mutex_lock(&sessao);
  if (perfis_sessao_atual(g)) return 1;
  pthread_mutex_unlock(&sessao);
  return 0;
}
int perfis_sessao_tentar(uint64_t g) {
  if (pthread_mutex_trylock(&sessao)) return -1;
  if (perfis_sessao_atual(g)) return 1;
  pthread_mutex_unlock(&sessao);
  return 0;
}
void perfis_sessao_destravar(void) { pthread_mutex_unlock(&sessao); }

// ---- a costura, parada no meio quando `parar`
static int parar, dentro, seguir, costuras;
static int igual;                     // a PROXIMA costura nao acha diferenca
static char baseVista[4096];
static void meio(void) {
  pthread_mutex_lock(&trava);
  if (parar) {
    dentro = 1; pthread_cond_broadcast(&sinal);
    while (!seguir) pthread_cond_wait(&sinal, &trava);
    parar = dentro = seguir = 0;
  }
  pthread_mutex_unlock(&trava);
}
int ajustes_mesclar_blob(const char *b, char **s) {
  *s = NULL;
  meio();
  // Depois da parada: a base tem de continuar inteira, mesmo que a do ciclo
  // tenha sido solta nesse meio (o ASan acusa).
  snprintf(baseVista, sizeof baseVista, "%s", b);
  __atomic_add_fetch(&costuras, 1, __ATOMIC_RELAXED);
  if (igual) { igual = 0; return 0; }
  *s = malloc(strlen(b) + 32);
  sprintf(*s, "{\"desta_tv\":1,%s", b + 1);
  return 1;
}
static int rwSujo;
int rewatch_sujo(void) { int s = rwSujo; rwSujo = 0; return s; }
char *rewatch_blob_costurar(const char *b) {
  char *s;
  s = malloc(strlen(b) + 32);
  sprintf(s, "{\"rewatch\":1,%s", b + 1);
  return s;
}

// ---- a procura de ajuste mudado
static unsigned long long ajustesHash = 1;
static pthread_t principalFio;
static int hashNoDesenho, hashFeitos, pararHash;
unsigned long long ajustes_sync_hash(void) {
  unsigned long long h = __atomic_load_n(&ajustesHash, __ATOMIC_RELAXED);
  if (pthread_equal(pthread_self(), principalFio)) hashNoDesenho++;
  else __atomic_add_fetch(&hashFeitos, 1, __ATOMIC_RELAXED);
  if (pararHash) { pararHash = 0; meio(); }
  return h;
}

static int pushes, pushes1;            // todos, e os do perfil 1
static char corpoPush[4096];
char *sessao_rpc(const char *f, const char *c, int *st) {
  if (!strcmp(f, "sync_push_profile_settings_blob")) {
    snprintf(corpoPush, sizeof corpoPush, "%s", c);
    __atomic_add_fetch(&pushes, 1, __ATOMIC_RELAXED);
    if (strstr(c, "\"p_profile_id\":1")) __atomic_add_fetch(&pushes1, 1, __ATOMIC_RELAXED);
    *st = 200;
    return strdup("null");
  }
  return so_rpc(f, c, st);
}
char *nuvem_rpc_com(const char *f, const char *c, const char *b, int *s) { (void)b; return sessao_rpc(f, c, s); }

// ---- o roteiro
static void parada(void) {            // comeca um ciclo e o segura na costura
  pthread_mutex_lock(&trava); parar = 1; pthread_mutex_unlock(&trava);
  sync_iniciar();
  for (int i = 0; i < 5000; i++) {
    pthread_mutex_lock(&trava);
    int d = dentro;
    pthread_mutex_unlock(&trava);
    if (d) return;
    sync_passo(1000); usleep(1000);
  }
  printf("  FALHOU: a costura nao comecou\n"); exit(1);
}
static void solta(void) {
  pthread_mutex_lock(&trava); seguir = 1; pthread_cond_broadcast(&sinal); pthread_mutex_unlock(&trava);
}
static void trocar(int novo) {        // perfis_definir_ativo + app.c
  int antes = ativo;
  pthread_mutex_lock(&sessao);
  __atomic_add_fetch(&geracao, 1, __ATOMIC_RELEASE);
  ativo = novo;
  pthread_mutex_unlock(&sessao);
  escolher(novo);
  sync_trocar_perfil(antes);
}
static void zerar(void) { pushes = pushes1 = costuras = 0; corpoPush[0] = baseVista[0] = 0; }

#define BLOB(v) "{\"features\":{\"player_settings\":{\"subtitle_preferred_language\":{\"type\":\"string\",\"value\":\"" v "\"}}}}"

int main(void) {
  pthread_mutexattr_t a;
  pthread_mutexattr_init(&a);
  pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
  pthread_mutex_init(&sessao, &a);
  setvbuf(stdout, NULL, _IOLBF, 0);
  principalFio = pthread_self();
  modoBlob = 1;                       // a conta tem blob nos dois perfis
  escolher(1);
  ciclo();                            // a conta aplica o dela: daqui em diante a TV manda

  printf("-- o desenho pede a sessao no meio da costura\n");
  sync_proteger_ajustes_locais();
  rwSujo = 1;
  parada();
  { int t = perfis_sessao_tentar(perfis_sessao_geracao());
    if (t == 1) perfis_sessao_destravar();
    confere("a sessao esta livre enquanto a costura roda", t == 1); }
  solta();
  ateTerminar();
  confere("costurou sobre o blob deste ciclo", !strcmp(baseVista, BLOB("en")));
  confere("subiu uma vez, com ajustes e reassistir na mesma base", pushes == 1 &&
          strstr(corpoPush, "\"p_profile_id\":1") &&
          strstr(corpoPush, "\"p_settings_json\":{\"rewatch\":1,\"desta_tv\":1,\"features\""));
  zerar();
  ciclo();
  confere("o que subiu nao fica pendente", !costuras && !pushes);
  if (falhas) return 1;               // daqui em diante a trava presa trancaria o teste

  printf("-- ajuste mudado sem aviso (so o arquivo)\n");
  zerar();
  hashNoDesenho = hashFeitos = 0;
  ajustesHash = 2;
  ciclo();
  confere("achado no fio do ciclo, nao no desenho", hashFeitos == 1 && !hashNoDesenho);
  confere("e sobe nesse mesmo ciclo", pushes == 1);
  zerar();
  ciclo();
  confere("sem mudanca nova, nada sobe", !costuras && !pushes);
  dados_apagar("ajustes-locais.txt");
  ajustesHash = 3;
  pararHash = 1;
  parada();
  sync_reaplicar_ajustes();           // a conta passa a mandar no meio da leitura
  ajustesHash = 4;                    // e o blob dela muda os ajustes: nao foi a pessoa
  solta();
  ateTerminar();
  { char *g = dados_ler("ajustes-locais.txt");
    confere("a conta mandou no meio da leitura: nada e marcado", !g && !pushes);
    free(g); }

  printf("-- troca de perfil no meio, com pendencia no perfil que entra\n");
  sync_marcar_ajustes_pendentes_perfil(2);
  zerar();
  sync_proteger_ajustes_locais();
  igual = 1;                          // "nada a subir" do 1 apagaria a pendencia do 2
  parada();
  trocar(2);
  solta();
  ateTerminar(); ateTerminar();       // o ciclo do 1 e descartado; o do 2 parte sozinho
  confere("nada do perfil 1 subiu", !pushes1);
  { char *p1 = dados_ler("ajustes-locais-p1.txt");
    confere("a pendencia do 1 ficou guardada com ele", p1 && p1[0] == '1');
    free(p1); }
  confere("a pendencia do 2 continuou de pe e subiu no blob dele", pushes == 1 &&
          strstr(corpoPush, "\"p_profile_id\":2") && strstr(corpoPush, "\"desta_tv\":1"));

  printf("-- a base e solta no meio, sem trocar a sessao\n");
  zerar();
  sync_proteger_ajustes_locais();
  parada();
  sync_reaplicar_ajustes();           // a conta manda de novo
  solta();
  ateTerminar();
  confere("a costura da base solta nao sobe", costuras == 1 && !pushes);

  printf("-- igual ao que a conta tem\n");
  ciclo();
  zerar();
  sync_proteger_ajustes_locais();
  igual = 1;
  ciclo();
  confere("sem diferenca, sem viagem", costuras == 1 && !pushes);
  ciclo();
  confere("e a pendencia acaba ali", costuras == 1);

  printf("%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
