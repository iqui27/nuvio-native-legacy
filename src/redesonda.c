// Pergunta se ha internet durante a travada — ver redesonda.h.
#include "redesonda.h"
#include "rede.h"
#include "redesaude.h"
#include <pthread.h>
#include <stdlib.h>

// De donos diferentes, e fora da politica de recuo de negcache.inc: uma falha
// aqui nao pode calar os pedidos de metadados.
static const char *const alvos[2] = {
  "https://catalog.nuvio.tv/manifest.json", "https://image.tmdb.org/"
};
static struct { int noAr, usado; unsigned desde; } sonda[2];

static void *perguntar(void *u) {
  int i = (int)(size_t)u, status = 0;
  char *corpo = rede_baixar_st(alvos[i], REDESONDA_PRAZO_S, NULL, &status);
#if defined(NV_ANDROID) || defined(NV_IOS)
  // So a libcurl avisa o detector. Aqui o pedido pode ter ido (ou voltado) pelo
  // HTTP do sistema, e o que vale e o resultado das duas vias.
  rede_saude_nota(corpo || status > 0 ? 0 : 7, alvos[i]);
#endif
  free(corpo);
  __atomic_store_n(&sonda[i].noAr, 0, __ATOMIC_RELEASE);
  return NULL;
}

void redesonda_passo(unsigned agora) {
  for (int i = 0; i < 2; i++) {
    pthread_t t;
    if (__atomic_load_n(&sonda[i].noAr, __ATOMIC_ACQUIRE) ||
        (sonda[i].usado && agora - sonda[i].desde < REDESONDA_CADENCIA_MS)) continue;
    sonda[i].usado = 1; sonda[i].desde = agora;
    __atomic_store_n(&sonda[i].noAr, 1, __ATOMIC_RELEASE);
    if (pthread_create(&t, NULL, perguntar, (void *)(size_t)i) == 0) pthread_detach(t);
    else __atomic_store_n(&sonda[i].noAr, 0, __ATOMIC_RELEASE);
  }
}
