#ifndef TESTS_PROV_AUTH_STUB_H
#define TESTS_PROV_AUTH_STUB_H

#include "dados.h"
#include "diario.h"
#include <stdio.h>

// Os testes isolados de OAuth substituem o disco e nao tem journal.
int diario_provedor_revogar(int destino, int perfil) {
  (void)destino; (void)perfil;
  return 1;
}

void dados_uuid(char *dst, unsigned tam) {
  snprintf(dst, tam, "00000000-0000-4000-8000-000000000099");
}

#endif
