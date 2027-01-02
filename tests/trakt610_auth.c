// #610: exercise the real auth state machine with deterministic HTTP responses.
#include "stub_perfisessao.h"
#define main perfil_main
#define rede_postar_st_retry perfil_postar_retry
#define sync_empurrar_credencial perfil_empurrar
#define sessao_logada perfil_logada
#include "traktauth_perfil.c"
#undef sessao_logada
#undef rede_postar_st_retry
#undef sync_empurrar_credencial
#undef main
#define credfio_resultado resultado_observado
#include "../src/traktauth.c"
#undef credfio_resultado
int credfio_resultado(const char *provider, int *res);
static int pushConsumido;
int resultado_observado(const char *p, int *r) {
  int pronto = credfio_resultado(p, r);
  if (pronto) pushConsumido++;
  return pronto;
}
int sessao_identidade_local_copiar(char *u, size_t nu, char *j, size_t nj) {
  (void)nu; (void)nj; u[0] = j[0] = 0; return 0;
}
const char *sessao_usuario(void) { return ""; }

static int respostas429 = 1, retry = 90, pedidos;
char *rede_postar_st_retry(const char *u, int s, const char *const *c,
                           const char *b, int *st, int *ra) {
  pedidos++;
  if (respostas429) { respostas429--; *st = 429; *ra = retry; return strdup(""); }
  *ra = 0;
  return rede_postar_st(u, s, c, b, st);
}
static pthread_mutex_t pushTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pushCond = PTHREAD_COND_INITIALIZER;
static int pushEntrou, pushSolto;
static int pushResposta = 1, logadaFake;
static const char *pushTokenEsperado;
int sessao_logada(void) { return logadaFake; }
int sync_empurrar_credencial(const char *p, const char *j) {
  pthread_mutex_lock(&pushTrava);
  if (pushTokenEsperado) {
    char enviado[64];
    assert(!strcmp(p, "trakt"));
    assert(js_texto(j, j + strlen(j), "access_token", enviado, sizeof enviado));
    assert(!strcmp(enviado, pushTokenEsperado));
  }
  pushEntrou = 1; pthread_cond_broadcast(&pushCond);
  while (!pushSolto) pthread_cond_wait(&pushCond, &pushTrava);
  int resposta = pushResposta;
  pthread_mutex_unlock(&pushTrava);
  return resposta;
}
static void terminar(void) {
  for (int i = 0; i < 3000 && !fioPronto; i++) usleep(1000);
  assert(fioPronto);
}

static void consumirPush(unsigned agora) {
  int antes = pushConsumido;
  for (int i = 0; i < 3000 && pushConsumido == antes; i++) {
    traktauth_passo(agora);
    if (pushConsumido == antes) usleep(1000);
  }
  assert(pushConsumido == antes + 1);
}

static void conferirPersistido(const char *tk, int pendente) {
  char *linha = dados_ler("trakt-p1.txt");
  char *col[7] = {0};
  assert(linha);
  separarColunas(linha, col);
  assert(col[5]);
  printf("persistido: token=%s pendência=%s (esperado %s/%d)\n",
         col[0], col[5], tk, pendente);
  fflush(stdout);
  assert(!strcmp(col[0], tk));
  assert(col[5][0] == '0' + pendente && !col[5][1]);
  free(linha);
}

static void renovacaoComPushAntigo(int respostaAntiga, int respostaNova,
                                  int concluirAposAtivacao, unsigned agora) {
  printf("cenário: envio antigo=%d, envio novo=%d, conclusão após ativação=%d\n",
         respostaAntiga, respostaNova, concluirAposAtivacao);
  traktauth_esquecer();
  snprintf(token, sizeof token, "ANTIGO");
  snprintf(refresh, sizeof refresh, "R-ANTIGO");
  usuarioCopiar(usuarioEstado);
  estado = TRA_LIGADO;
  pushPendente = 1;
  gravar();
  trakt_definir(token, nuvem_trakt_cliente());

  logadaFake = 1;
  pthread_mutex_lock(&pushTrava);
  pushEntrou = pushSolto = 0;
  pushResposta = respostaAntiga;
  pushTokenEsperado = "ANTIGO";
  pthread_mutex_unlock(&pushTrava);
  empurrarParaConta();

  gerFio = geracao;
  perfilFio = perfil;
  usuarioCopiar(usuarioFio);
  snprintf(accessFio, sizeof accessFio, "%s", token);
  snprintf(refreshFio, sizeof refreshFio, "%s", refresh);
  notaSelo(perfil, "", token, refresh, origemRefreshFio);
  vinculoRefreshFio[0] = 0;
  fioRenovar(NULL);
  assert(tokenNovoLer() && !strcmp(token, "RENOVADO-P1"));
  conferirPersistido("RENOVADO-P1", 1);
  // A janela entre o fio publicar o token sob a trava e sinalizar fioPronto.
  fioVivo = 1;
  fioPronto = 0;
  assert(pushGeracao == pushGeracaoAtual);
  if (concluirAposAtivacao) {
    fioPronto = 1;
    traktauth_passo(agora);
    assert(pushGeracao != pushGeracaoAtual);
  }
  pthread_mutex_lock(&pushTrava);
  pushSolto = 1;
  pthread_cond_broadcast(&pushCond);
  pthread_mutex_unlock(&pushTrava);
  consumirPush(agora + 1000);
  puts("resultado antigo consumido");
  fflush(stdout);
  conferirPersistido("RENOVADO-P1", 1);
  if (!concluirAposAtivacao) {
    assert(tokenNovoLer() && nMigracoes == 1 && !strcmp(definido, "ANTIGO"));
  }

  pthread_mutex_lock(&pushTrava);
  pushResposta = 0;
  pushTokenEsperado = "RENOVADO-P1";
  pthread_mutex_unlock(&pushTrava);
  fioPronto = 1;
  traktauth_passo(agora + 70000);
  assert(!tokenNovoLer() && !nMigracoes && !strcmp(definido, "RENOVADO-P1"));
  assert(pushGeracao == pushGeracaoAtual);
  conferirPersistido("RENOVADO-P1", 1);
  consumirPush(agora + 71000);
  conferirPersistido("RENOVADO-P1", 1);

  // Reinicio do estado em memoria: o retry depende da pendencia no disco.
  zerarEstado();
  assert(traktauth_carregar());
  assert(pushPendente && !strcmp(token, "RENOVADO-P1"));
  pthread_mutex_lock(&pushTrava);
  pushResposta = respostaNova;
  pthread_mutex_unlock(&pushTrava);
  traktauth_passo(agora + 140000);
  consumirPush(agora + 141000);
  conferirPersistido("RENOVADO-P1", 0);
  puts("renovação: pendência preservada até o envio do token novo");
}

int main(void) {
  traktauth_comecar(); terminar();
  assert(traktauth_estado() == TRA_PEDINDO && traktauth_aguardando());
  assert(strstr(traktauth_erro(), "Trakt limitou"));
  traktauth_passo(1000);
  traktauth_passo(90999); assert(pedidos == 1);
  traktauth_passo(91000); terminar();
  assert(traktauth_estado() == TRA_AGUARDANDO);
  respostas429 = 1; retry = 120;
  traktauth_passo(92000); terminar();
  assert(traktauth_estado() == TRA_AGUARDANDO);
  assert(strstr(traktauth_erro(), "Trakt limitou"));
  traktauth_passo(93000);
  int antes = pedidos;
  traktauth_passo(212999); assert(pedidos == antes);
  traktauth_passo(213000); terminar();
  traktauth_passo(214000); assert(traktauth_estado() == TRA_LIGADO);
  // Repeated 429 without a header doubles the delay; Back does not bypass it.
  traktauth_esquecer();
  respostas429 = 3; retry = 0;
  traktauth_comecar(); terminar();
  traktauth_passo(300000);
  traktauth_cancelar(); traktauth_comecar();
  antes = pedidos;
  traktauth_passo(309999); assert(pedidos == antes);
  traktauth_passo(310000); terminar(); traktauth_passo(311000);
  antes = pedidos;
  traktauth_passo(330999); assert(pedidos == antes);
  traktauth_passo(331000); terminar(); traktauth_passo(332000);
  antes = pedidos;
  traktauth_passo(371999); assert(pedidos == antes);
  traktauth_passo(372000); terminar();
  // A server delay cannot keep a device flow alive past its expiry.
  expiraEm = (long)time(NULL) + 2;
  respostas429 = 1; retry = 2147483647;
  traktauth_passo(380000); terminar();
  assert(esperaMs <= 2000u);
  expiraEm = (long)time(NULL) - 1;
  traktauth_passo(381000);
  assert(traktauth_estado() == TRA_ERRO && !traktauth_aguardando());
  // Refresh 429 preserves the session and observes headers longer than 60 s.
  traktauth_esquecer();
  snprintf(token, sizeof token, "OLD"); snprintf(refresh, sizeof refresh, "R1");
  usuarioCopiar(usuarioEstado); estado = TRA_LIGADO; renovacaoPend = 1;
  respostas429 = 1; retry = 180;
  traktauth_passo(400000); terminar(); traktauth_passo(401000);
  antes = pedidos;
  traktauth_passo(580999); assert(pedidos == antes);
  traktauth_passo(581000); terminar(); traktauth_passo(582000);
  assert(traktauth_estado() == TRA_LIGADO && !strcmp(token, "RENOVADO-P1"));
  // Complete a real credential push only after disconnect writes its marker.
  assert(credfio_iniciar("trakt", "{}"));
  pushGeracao = pushGeracaoAtual;
  pthread_mutex_lock(&pushTrava);
  while (!pushEntrou) pthread_cond_wait(&pushCond, &pushTrava);
  traktauth_desconectar();
  pushSolto = 1; pthread_cond_broadcast(&pushCond);
  pthread_mutex_unlock(&pushTrava);
  for (int i = 0; i < 3000 && !pushConsumido; i++) {
    traktauth_passo(583000);
    if (!pushConsumido) usleep(1000);
  }
  assert(pushConsumido == 1);
  assert(contem("trakt-p1.txt", "!"));
  assert(traktauth_perfil() == 1 && !trakt_ativo() && traktauth_desconectado());
  assert(!traktauth_carregar_perfil(1) && traktauth_desconectado());
  // A response from the disconnected generation cannot recreate its token.
  gerFio = geracao - 1; perfilFio = 1; usuarioCopiar(usuarioFio);
  snprintf(refreshFio, sizeof refreshFio, "R1");
  fioRenovar(NULL);
  assert(contem("trakt-p1.txt", "!") && !token[0]);
  traktauth_comecar(); terminar();
  traktauth_passo(700000); terminar(); traktauth_passo(701000);
  assert(traktauth_estado() == TRA_LIGADO && !traktauth_desconectado());
  renovacaoComPushAntigo(1, 1, 0, 800000);
  renovacaoComPushAntigo(-1, -1, 0, 1200000);
  renovacaoComPushAntigo(1, 1, 1, 1600000);
  renovacaoComPushAntigo(-1, -1, 1, 2000000);
  puts("#610 auth: PASS (Retry-After, backoff, profile disconnect, stale response, reconnect)");
  return 0;
}
