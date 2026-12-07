#include "debrid_auth.h"
#include "rede.h"

#include <assert.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *base;
static const char *tlsbase;
static time_t agoraConta = 4070908800LL - 7 * 86400;

time_t debrid_auth_test_time(time_t *dst) {
  if (dst) *dst = agoraConta;
  return agoraConta;
}

/* Route the existing account calls through real HTTP to the fixture server. */
static char *conta(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  const char *rota = strstr(url, "://");
  char local[512];
  assert(rota && (rota = strchr(rota + 3, '/')));
  snprintf(local, sizeof local, "%s%s", base, rota);
  return corpo ? rede_postar_st(local, s, cab, corpo, st) : rede_baixar_st(local, s, cab, st);
}
char *debrid_auth_test_get(const char *url, int s, const char *const *cab, int *st) {
  return conta(url, s, cab, NULL, st);
}
char *debrid_auth_test_post(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  return conta(url, s, cab, corpo, st);
}

static void contas(void) {
  for (int q = 0; q < DEBRID_N; q++) {
    const char *servico = debrid_servico_id(q);
    DebridStatusConta status;
    char msg[64], data[16];
    debrid_definir_chave_local(servico, "fixture-secret-account");
    assert(!debrid_status_cache(q, &status));
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    assert(debrid_status_cache(q, &status));
    assert(status.estado == DEBRID_CONTA_PREMIUM && status.tempoExpiracao == 4070908800LL);
    assert(status.diasRestantes == 7 && status.expirandoEmBreve && !status.expirado);
    assert(status.consultadoEm == agoraConta && !strcmp(status.msg, "premium") && strlen(status.data) == 10);
    assert(debrid_aviso_expiracao(q, &status));
    assert(debrid_testar_conta(q, msg, sizeof msg, data, sizeof data));
    if (q == DEBRID_AD) assert(debrid_testar_alldebrid(msg, sizeof msg, data, sizeof data));
    agoraConta--;
    assert(!debrid_aviso_expiracao(q, &status));
    assert(status.diasRestantes == 8 && !status.expirandoEmBreve);
    agoraConta = 4070908799LL;
    assert(debrid_aviso_expiracao(q, &status) && status.diasRestantes == 1 && !status.expirado);
    agoraConta++;
    assert(debrid_aviso_expiracao(q, &status) && status.expirado && !status.expirandoEmBreve);
    assert(status.estado == DEBRID_CONTA_SEM_PLANO && status.diasRestantes == 0);
    agoraConta = 4070908800LL - 7 * 86400;
    debrid_abrir_sessao(7); /* same numeric session and same device-local key */
    assert(!debrid_status_cache(q, &status));
    debrid_definir_chave_local(servico, "");
  }
  DebridStatusConta status;
  debrid_definir_chave_local("premiumize", "fixture-secret-range");
  agoraConta = (time_t)LLONG_MIN;
  assert(debrid_testar_conta(DEBRID_PM, NULL, 0, NULL, 0));
  assert(debrid_status_cache(DEBRID_PM, &status) && status.diasRestantes == INT_MAX);
  debrid_definir_chave_local("premiumize", "fixture-secret-invalid");
  assert(!debrid_testar_conta(DEBRID_PM, NULL, 0, NULL, 0));
  assert(debrid_status_cache(DEBRID_PM, &status) && status.tempoExpiracao == 0);
  debrid_esquecer();
  assert(!debrid_status_cache(DEBRID_PM, &status));
  debrid_definir_chave_local("premiumize", "");
}

static DebridAuth *criar(int q, const char *valor) {
  DebridAuthConfig config = { .servico = q, .baseUrl = base,
                             .clientId = q == DEBRID_RD ? valor : NULL,
                             .app = q != DEBRID_RD ? valor : NULL };
  DebridAuth *a = debrid_auth_criar(&config);
  assert(a);
  return a;
}

static void sucesso(int q) {
  static const char *const tokens[] = { "fixture-secret-rd-access", "fixture-secret-tb", "", "fixture-secret-ad" };
  DebridAuth *a = criar(q, "success");
  DebridAuthStatus s;
  DebridAuthCredencial c;
  assert(debrid_auth_passo(a, 1000) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_status(a, &s) == DEBRID_AUTH_AGUARDANDO);
  assert(s.codigo[0] && s.urlVerificacao[0] && s.urlQr[0]);
  if (q == DEBRID_TB) {
    assert(!strcmp(s.urlQr, "https://torbox.app/oauth/device?app=Nuvio"));
    assert(s.proximaConsultaEmMs >= 6000 && s.expiraEmMs > 1000);
  }
  assert(debrid_auth_passo(a, 1001) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_passo(a, 6500) == DEBRID_AUTH_AGUARDANDO); /* pending */
  assert(!debrid_auth_credencial_copiar(a, &c));
  DebridAuthEstado e = debrid_auth_passo(a, 12000);
  if (q == DEBRID_RD) {
    assert(e == DEBRID_AUTH_AGUARDANDO);
    e = debrid_auth_passo(a, 12050); /* token exchange */
  }
  assert(e == DEBRID_AUTH_VINCULADO);
  assert(debrid_auth_credencial_copiar(a, &c) && !strcmp(c.apiKey, tokens[q]));
  assert(debrid_origem(debrid_servico_id(q)) == 2);
  assert(c.geracao == debrid_conta_geracao(q));
  if (q == DEBRID_RD) {
    assert(!strcmp(c.refreshToken, "fixture-secret-rd-refresh") && c.expiraEmMs > 12050);
    assert(debrid_auth_renovar(a));
    assert(debrid_auth_passo(a, 13000) == DEBRID_AUTH_VINCULADO);
    assert(debrid_auth_credencial_copiar(a, &c));
    assert(!strcmp(c.apiKey, "fixture-secret-rd-access-2") && !strcmp(c.refreshToken, "fixture-secret-rd-refresh-2"));
  } else assert(!c.refreshToken[0] && !c.expiraEmMs);
  debrid_esquecer();
  assert(!debrid_auth_credencial_copiar(a, &c) && !c.apiKey[0]);
  assert(debrid_auth_status(a, &s) == DEBRID_AUTH_DESCARTADO && !s.codigo[0]);
  debrid_auth_liberar(a);
  debrid_definir_chave_local(debrid_servico_id(q), "");
}

static void terminais(int q) {
  const char *const casos[] = { "expired", "denied", "redirect", "badurl" };
  const DebridAuthEstado estados[] = { DEBRID_AUTH_EXPIRADO, DEBRID_AUTH_NEGADO,
                                     DEBRID_AUTH_ERRO, DEBRID_AUTH_ERRO };
  for (unsigned i = 0; i < sizeof casos / sizeof *casos; i++) {
    DebridAuth *a = criar(q, casos[i]);
    DebridAuthEstado e = debrid_auth_passo(a, 0);
    if (i < 2) {
      assert(e == DEBRID_AUTH_AGUARDANDO);
      e = debrid_auth_passo(a, 6000);
    }
    assert(e == estados[i]);
    assert(debrid_origem(debrid_servico_id(q)) == 0);
    debrid_auth_liberar(a);
  }

  DebridAuth *a = criar(q, "timeout");
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_passo(a, 12000) == DEBRID_AUTH_EXPIRADO);
  debrid_auth_liberar(a);

  a = criar(q, "cancel");
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_AGUARDANDO);
  debrid_auth_cancelar(a);
  assert(debrid_auth_passo(a, 6000) == DEBRID_AUTH_CANCELADO);
  debrid_auth_liberar(a);

  a = criar(q, "generation");
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_AGUARDANDO);
  debrid_abrir_sessao(7);
  assert(debrid_auth_passo(a, 6000) == DEBRID_AUTH_DESCARTADO);
  debrid_auth_liberar(a);
  assert(debrid_origem(debrid_servico_id(q)) == 0);
}

static void qrEBackoff(void) {
  DebridAuth *a = criar(DEBRID_TB, "longqr");
  DebridAuthStatus s;
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_status(a, &s) == DEBRID_AUTH_AGUARDANDO);
  assert(!strcmp(s.urlVerificacao, "https://tor.box/link"));
  assert(!s.urlQr[0]); /* must not encode a truncated verification URL */
  debrid_auth_liberar(a);

  a = criar(DEBRID_TB, "rate");
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_PEDINDO); /* 429 on start */
  assert(debrid_auth_passo(a, 11000) == DEBRID_AUTH_PEDINDO);
  assert(debrid_auth_passo(a, 13000) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_passo(a, 18500) == DEBRID_AUTH_AGUARDANDO); /* 429 on polling */
  assert(debrid_auth_status(a, &s) == DEBRID_AUTH_AGUARDANDO && s.proximaConsultaEmMs >= 30500);
  assert(debrid_auth_passo(a, 30000) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_passo(a, 32000) == DEBRID_AUTH_VINCULADO);
  debrid_auth_liberar(a);

  a = criar(DEBRID_TB, "no_expiry");
  assert(debrid_auth_passo(a, 1000) == DEBRID_AUTH_AGUARDANDO);
  assert(debrid_auth_status(a, &s) == DEBRID_AUTH_AGUARDANDO && s.expiraEmMs >= 601000);
  debrid_auth_liberar(a);

  a = criar(DEBRID_TB, "past_expiry");
  assert(debrid_auth_passo(a, 1000) == DEBRID_AUTH_EXPIRADO);
  debrid_auth_liberar(a);

  a = criar(DEBRID_TB, "bad_expiry");
  assert(debrid_auth_passo(a, 1000) == DEBRID_AUTH_ERRO);
  debrid_auth_liberar(a);
  debrid_definir_chave_local("torbox", "");
}

static void *passoLento(void *ctx) {
  (void)debrid_auth_passo(ctx, 6000);
  return NULL;
}

static void descartaRespostaEmVoo(int trocarPerfil) {
  DebridAuth *a = criar(DEBRID_TB, trocarPerfil ? "inflightprofile" : "inflightcancel");
  DebridAuthStatus s;
  pthread_t fio;
  assert(debrid_auth_passo(a, 0) == DEBRID_AUTH_AGUARDANDO);
  assert(pthread_create(&fio, NULL, passoLento, a) == 0);
  /* The barrier opens only after the mock received the blocked token request. */
  char barrier[512];
  snprintf(barrier, sizeof barrier, "%s/barrier/%s", base, trocarPerfil ? "inflightprofile" : "inflightcancel");
  int st = 0;
  char *r = rede_baixar_st(barrier, 5, NULL, &st);
  assert(r && st == 200);
  free(r);
  if (trocarPerfil) debrid_abrir_sessao(7);
  else debrid_auth_cancelar(a);
  assert(pthread_join(fio, NULL) == 0);
  assert(debrid_auth_status(a, &s) == (trocarPerfil ? DEBRID_AUTH_DESCARTADO : DEBRID_AUTH_CANCELADO));
  assert(!s.codigo[0] && debrid_origem("torbox") == 0);
  debrid_auth_liberar(a);
}

int main(int argc, char **argv) {
  assert(argc == 3);
  base = argv[1];
  tlsbase = argv[2];
  const char *const invalidas[] = { "http://example.com", "http://127.0.0.1.example.com",
    "http://127.0.0.1@192.0.2.1", "http://127.0.0.10", "https://example.com" };
  for (unsigned i = 0; i < sizeof invalidas / sizeof *invalidas; i++) {
    DebridAuthConfig config = { .servico = DEBRID_TB, .baseUrl = invalidas[i] };
    assert(!debrid_auth_criar(&config));
  }
  DebridAuthConfig config = { .servico = DEBRID_TB, .baseUrl = tlsbase, .app = "success" };
  DebridAuth *a = debrid_auth_criar(&config);
  assert(a && debrid_auth_passo(a, 0) == DEBRID_AUTH_ERRO); /* self-signed cert rejected */
  debrid_auth_liberar(a);
  contas();
  const int servicos[] = { DEBRID_RD, DEBRID_AD, DEBRID_TB };
  for (unsigned i = 0; i < sizeof servicos / sizeof *servicos; i++) {
    sucesso(servicos[i]);
    terminais(servicos[i]);
  }
  qrEBackoff();
  descartaRespostaEmVoo(0);
  descartaRespostaEmVoo(1);
  return 0;
}
