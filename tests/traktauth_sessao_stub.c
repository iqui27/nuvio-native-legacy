// Os dois testes de vínculo Trakt começam sem uma conta Nuvio autenticada.
#include "stub_perfisessao.h"
#include "sessao.h"

const char *sessao_usuario(void) { return ""; }
int sessao_identidade_local_copiar(char *u, size_t nu, char *jwt, size_t nj) {
  if (nu) u[0] = 0;
  if (nj) jwt[0] = 0;
  return 0;
}
