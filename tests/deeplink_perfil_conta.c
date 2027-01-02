// Conta de mentira para tests/deeplink_perfil.c: perfis.c de verdade, com a
// lista e o snapshot de travas postos a mao (sem servidor).
#include "../src/perfis.c"

// 1 principal, 2 livre, 3 com PIN.
void teste_conta(int confirmada, int atual) {
  int i;
  memset(lista, 0, sizeof lista);
  n = 3;
  for (i = 0; i < n; i++) {
    lista[i].indice = i + 1;
    snprintf(lista[i].nome, sizeof lista[i].nome, "P%d", i + 1);
  }
  lista[0].primario = 1;
  lista[2].temPin = 1;
  atomic_store(&ativo, atual);
  atomic_store(&pinEstadoConfirmado, confirmada);
}
