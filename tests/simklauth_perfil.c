// O VINCULO DO SIMKL E POR PERFIL, como o do Trakt (ver traktauth_perfil.c).
//
// simkl.txt era um por aparelho: o perfil 2 lia as listas e o "continuar" do
// Simkl do perfil 1. Aqui: o arquivo antigo vira o do perfil 1 e so dele, a
// troca nao deixa token, autorizar no 2 grava so o do 2, sair apaga todos.
// Disco e rede sao dubles em memoria; tokens de mentira.
#include "simklauth.h"
#include "prov_auth_stub.h"
#include "sync.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ARQ_MAX 32
static struct { char nome[48]; char *conteudo; } arqs[ARQ_MAX];
static pthread_mutex_t travaArq = PTHREAD_MUTEX_INITIALIZER;
static int achar(const char *nome) {
  int i;
  for (i = 0; i < ARQ_MAX; i++) if (arqs[i].conteudo && !strcmp(arqs[i].nome, nome)) return i;
  return -1;
}
char *dados_ler(const char *nome) {
  char *r = NULL; int i;
  pthread_mutex_lock(&travaArq);
  i = achar(nome);
  if (i >= 0) r = strdup(arqs[i].conteudo);
  pthread_mutex_unlock(&travaArq);
  return r;
}
int dados_gravar(const char *nome, const char *c) {
  int i;
  pthread_mutex_lock(&travaArq);
  i = achar(nome);
  if (i < 0) for (i = 0; i < ARQ_MAX && arqs[i].conteudo; i++) { }
  assert(i < ARQ_MAX);
  free(arqs[i].conteudo);
  snprintf(arqs[i].nome, sizeof arqs[i].nome, "%s", nome);
  arqs[i].conteudo = strdup(c);
  pthread_mutex_unlock(&travaArq);
  return 1;
}
int dados_apagar(const char *nome) {
  int i;
  pthread_mutex_lock(&travaArq);
  i = achar(nome);
  if (i >= 0) { free(arqs[i].conteudo); arqs[i].conteudo = NULL; }
  pthread_mutex_unlock(&travaArq);
  return i >= 0;
}
static int existe(const char *n) { char *b = dados_ler(n); free(b); return b != NULL; }
static int contem(const char *n, const char *t) {
  char *b = dados_ler(n); int s = b && strstr(b, t); free(b); return s;
}

const char *nuvem_simkl_cliente(void) { return "cliente-teste"; }
const char *nuvem_simkl_app(void)     { return "nuvio"; }
void nuvem_url_escapar(const char *v, char *d, unsigned t) { snprintf(d, t, "%s", v); }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_sessao_travar(uint64_t g) { return g == 1; }
int perfis_sessao_tentar(uint64_t g) { return perfis_sessao_travar(g); }
void perfis_sessao_destravar(void) {}
const char *sessao_usuario(void) { return ""; }
int sessao_identidade_local_copiar(char *u, size_t nu, char *jwt, size_t nj) {
  if (nu) u[0] = 0;
  if (nj) jwt[0] = 0;
  return 0;
}
int sync_credencial_pedido(SyncCredencialPedido *p) { (void)p; return 0; }
int sync_empurrar_credencial_pedido(const SyncCredencialPedido *p, const char *prov, const char *j) {
  (void)p; (void)prov; (void)j; assert(0); return 0;
}
int  sync_empurrar_credencial(const char *p, const char *j) { (void)p; (void)j; return 0; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
char *rede_baixar_st(const char *url, int seg, const char *const *cab, int *st) {
  (void)seg; (void)cab;
  *st = 200;
  if (strstr(url, "/oauth/pin/")) return strdup("{\"result\":\"OK\",\"access_token\":\"SIMKL-FALSO-P2\"}");
  return strdup("{\"result\":\"OK\",\"user_code\":\"PIN123\",\"verification_url\":\"https://simkl.com/pin\",\"expires_in\":900}");
}

static unsigned relogio = 1000;
static int rodaAte(int (*c)(void), int ms) {
  int t;
  for (t = 0; t < ms; t += 5) {
    relogio += 5000;   // o poll do Simkl e de 5 s; o relogio anda por ele
    simklauth_passo(relogio);
    if (c()) return 1;
    usleep(5000);
  }
  return c();
}
static int ligadoP2(void) { return contem("simkl-p2.txt", "SIMKL-FALSO-P2"); }

// Optional in simklauth.c, but macOS does not link a weak symbol nobody defines.
static int limpezas;
void simklprox_esquecer(void) { limpezas++; }

int main(void) {
  simklauth_esquecer();
  dados_gravar("simkl.txt", "SIMKL-FALSO-P1\n");
  assert(simklauth_carregar_perfil(2) == 0);
  assert(!existe("simkl.txt") && contem("simkl-p1.txt", "SIMKL-FALSO-P1"));
  assert(!existe("simkl-p2.txt") && !simklauth_token()[0]);
  printf("ok  simkl.txt antigo migra para o perfil 1 e o 2 nao herda\n");

  assert(simklauth_trocar_perfil(1) == 1);
  assert(!strcmp(simklauth_token(), "SIMKL-FALSO-P1") && simklauth_estado() == SMK_LIGADO);
  assert(simklauth_trocar_perfil(1) == 0);
  assert(simklauth_trocar_perfil(2) == 1);
  assert(!simklauth_token()[0] && simklauth_estado() == SMK_PARADO);
  printf("ok  troca de perfil leva e traz o vinculo de cada um\n");

  simklauth_comecar();
  assert(rodaAte(ligadoP2, 3000));
  assert(!strcmp(simklauth_token(), "SIMKL-FALSO-P2"));
  assert(contem("simkl-p1.txt", "SIMKL-FALSO-P1"));
  assert(simklauth_trocar_perfil(1) == 1 && !strcmp(simklauth_token(), "SIMKL-FALSO-P1"));
  printf("ok  autorizar no perfil 2 grava so simkl-p2.txt\n");

  // A biblioteca guardada (simklbib.h) e do vinculo do perfil: desvincular o
  // 2 apaga so a do 2.
  dados_gravar("simkl-biblioteca-p1.txt", "x");
  dados_gravar("simkl-biblioteca-p2.txt", "x");
  assert(simklauth_trocar_perfil(2) == 1);
  unsigned long long cargaCred = simklauth_credencial_copiar(NULL, 0);
  assert(simklauth_credencial_travar(cargaCred, 2, "Authorization: Bearer SIMKL-FALSO-P2"));
  simklauth_credencial_destravar();
  int antes = limpezas;
  simklauth_desconectar();
  assert(limpezas == antes + 1);
  assert(!simklauth_credencial_travar(cargaCred, 2, "Authorization: Bearer SIMKL-FALSO-P2"));
  assert(!existe("simkl-biblioteca-p2.txt") && existe("simkl-biblioteca-p1.txt"));
  assert(simklauth_trocar_perfil(1) == 1 && !strcmp(simklauth_token(), "SIMKL-FALSO-P1"));
  printf("ok  desvincular apaga so a biblioteca guardada do perfil\n");

  // Recarregar a credencial no MESMO perfil invalida consultas em andamento;
  // a copia antiga continua inteira, nunca aponta para o buffer vivo.
  char copia[300];
  unsigned long long cred = simklauth_credencial_copiar(copia, sizeof copia);
  assert(!strcmp(copia, "SIMKL-FALSO-P1"));
  dados_gravar("simkl-p1.txt", "SIMKL-OUTRA-CONTA\n");
  assert(simklauth_carregar());
  assert(simklauth_credencial_copiar(NULL, 0) != cred);
  assert(!strcmp(copia, "SIMKL-FALSO-P1"));
  cred = simklauth_credencial_copiar(copia, sizeof copia);
  assert(!strcmp(copia, "SIMKL-OUTRA-CONTA"));
  assert(simklauth_carregar() && simklauth_credencial_copiar(NULL, 0) == cred);

  // 401: so o da credencial atual apaga, e so a biblioteca deste perfil.
  dados_gravar("simkl-biblioteca-p3.txt", "x");
  assert(!simklauth_invalidar_se(cred + 1) && existe("simkl-biblioteca-p1.txt"));
  assert(simklauth_credencial_travar(cred, 1, "Authorization: Bearer SIMKL-OUTRA-CONTA"));
  simklauth_credencial_destravar();
  assert(!simklauth_credencial_travar(cred, 2, "Authorization: Bearer SIMKL-OUTRA-CONTA"));
  assert(!simklauth_credencial_travar(cred, 1, "Authorization: Bearer OUTRA"));
  assert(simklauth_invalidar_se(cred));
  assert(!simklauth_credencial_travar(cred, 1, "Authorization: Bearer SIMKL-OUTRA-CONTA"));
  assert(!existe("simkl-biblioteca-p1.txt") && existe("simkl-biblioteca-p3.txt"));
  printf("ok  401 do vinculo atual apaga a biblioteca do perfil\n");

  simklauth_esquecer();
  assert(simklauth_credencial_copiar(copia, sizeof copia) != cred && !copia[0]);
  assert(!existe("simkl-p1.txt") && !existe("simkl-p2.txt") && !simklauth_token()[0]);
  assert(!existe("simkl-biblioteca-p3.txt"));
  printf("ok  sair apaga o vinculo de todos os perfis\n");
  printf("simklauth_perfil: tudo ok\n");
  return 0;
}
