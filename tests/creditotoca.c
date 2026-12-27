// A intencao de tocar do Continuar/Rever da ficha da pessoa (src/creditotoca.h).
#include "creditotoca.h"
#include <assert.h>
int main(void) {
  CreditoToca p = { 0 };
  assert(!creditotoca_tomar(&p, "tt1", 10, "movie"));      // sem pedido
  creditotoca_armar(&p, "", 95396, "tv");
  assert(creditotoca_tomar(&p, "tt11280740", 95396, "series"));
  assert(!creditotoca_tomar(&p, "tt11280740", 95396, "series"));   // vale uma vez
  // O defeito: B abre pelo caminho da rede, e o Voltar reabre A.
  creditotoca_armar(&p, "", 95396, "tv");
  assert(!creditotoca_tomar(&p, "tt0000001", 1, "movie"));
  assert(!creditotoca_tomar(&p, "tt11280740", 95396, "series"));   // gasta por A
  creditotoca_armar(&p, "", 95396, "tv");
  assert(!creditotoca_tomar(&p, "tt0000002", 95396, "movie"));     // o filme de mesmo numero
  creditotoca_armar(&p, "tt1856101", 0, "movie");
  assert(creditotoca_tomar(&p, "tt1856101", 335984, "movie"));
  creditotoca_armar(&p, "tt1856101", 0, "movie");
  assert(!creditotoca_tomar(&p, NULL, 0, NULL));                   // falhou ou cancelou
  assert(!creditotoca_tomar(&p, "tt1856101", 0, "movie"));
  creditotoca_armar(&p, "", 1, "tv"); creditotoca_armar(&p, "", 2, "tv");
  assert(creditotoca_tomar(&p, "tt3", 2, "series"));               // o ultimo pedido manda
  creditotoca_armar(&p, "tt4", 4, "tv");
  assert(creditotoca_tomar(&p, "tt4", 4, "anime") == 2);           // o tipo e o do credito
  creditotoca_armar(&p, "tt5", 5, "movie");
  assert(creditotoca_tomar(&p, "tt5", 5, "anime") == 1);
  creditotoca_armar(&p, "", 0, "tv"); assert(!p.vale);
  puts("creditotoca: ok");
  return 0;
}
