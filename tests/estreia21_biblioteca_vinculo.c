// As mesmas respostas em memória dos testes de perfil. Guarda o trabalho
// até a tecla Voltar, sem depender da velocidade de uma thread ou da rede.
#include <pthread.h>
static void *(*pendente)(void *);
#define pthread_create(t, a, f, p) (pendente = (f), 0)
#define pthread_detach(t) ((void)0)
#ifdef TESTAR_TRAKT
#include "../src/traktauth.c"
#else
#include "../src/simklauth.c"
#endif
#undef pthread_create
#undef pthread_detach

#define main perfil_main
#ifdef TESTAR_TRAKT
#include "stub_perfisessao.h"
#define rede_postar_st_retry resposta_trakt
#include "traktauth_perfil.c"
#undef rede_postar_st_retry
static int semToken;
char *rede_postar_st_retry(const char *url, int s, const char *const *cab,
                           const char *corpo, int *st, int *retry) {
  if (semToken && strstr(url, "/oauth/device/token")) {
    *st = 200;
    return strdup("{}");
  }
  return resposta_trakt(url, s, cab, corpo, st, retry);
}
int sessao_identidade_local_copiar(char *u, size_t nu, char *j, size_t nj) {
  if (nu) u[0] = 0;
  if (nj) j[0] = 0;
  return 0;
}
const char *sessao_usuario(void) { return ""; }
#define iniciar traktauth_comecar
#define cancelar traktauth_cancelar
#define passo traktauth_passo
#define parado TRA_PARADO
#define conta "trakt-p1.txt"
#else
#include "simklauth_perfil.c"
#define iniciar simklauth_comecar
#define cancelar simklauth_cancelar
#define passo simklauth_passo
#define parado SMK_PARADO
#define conta "simkl-p1.txt"
#endif
#undef main

static void entregar(void) {
  assert(pendente);
  pendente(NULL);
  pendente = NULL;
}

int main(void) {
  iniciar();
  cancelar();
  entregar();
  passo(1000);
  assert(estado == parado && !pendente && !existe(conta));
#ifdef TESTAR_TRAKT
  iniciar();
  entregar();
  passo(2000);
  assert(existe("trakt-fluxo-p1.txt"));
  semToken = 1;
  entregar();
  passo(4000);
  assert(estado == TRA_ERRO && !existe("trakt-fluxo-p1.txt"));
  semToken = 0;
#endif
  iniciar();
  entregar();
  passo(10000);
  assert(pendente == fioPoll);
  cancelar();
  iniciar();  // outro OK antes de a autorização antiga chegar
  entregar();
  passo(20000);
  assert(!token[0] && !existe(conta) && pendente == fioPedir);
  assert(!existe("trakt-fluxo-p1.txt"));
  entregar();
  passo(30000);
  entregar();
  passo(40000);
  assert(token[0] && existe(conta));
  cancelar();
  assert(token[0] && existe(conta));
  puts("estreia21_biblioteca_vinculo: ok");
  return 0;
}
