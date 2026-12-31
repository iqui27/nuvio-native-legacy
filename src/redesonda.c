// Pergunta se ha internet durante a travada — ver redesonda.h.
#include "redesonda.h"
#include "rede.h"
#include "redesaude.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

// De donos diferentes, e fora da politica de recuo de negcache.inc: uma falha
// aqui nao pode calar os pedidos de metadados.
static const char *const alvos[2] = {
  "https://catalog.nuvio.tv/manifest.json", "https://image.tmdb.org/"
};
static struct { int noAr, usado; unsigned desde; } sonda[2];

#if defined(NV_ANDROID) || defined(NV_IOS)
static int falhasDe(const char *url) {
  RedeHost h[REDE_HOSTS_MAX];
  int n = rede_hosts_ler(h, REDE_HOSTS_MAX);
  const char *p = strstr(url, "://") + 3;
  size_t t = strcspn(p, "/");
  for (int i = 0; i < n; i++)
    if (strlen(h[i].host) == t && !memcmp(h[i].host, p, t)) return h[i].falhas;
  return 0;
}
#endif

static void *perguntar(void *u) {
  int i = (int)(size_t)u, status = 0;
#if defined(NV_ANDROID) || defined(NV_IOS)
  int antes = falhasDe(alvos[i]);
#endif
  char *corpo = rede_baixar_st(alvos[i], REDESONDA_PRAZO_S, NULL, &status);
#if defined(NV_ANDROID) || defined(NV_IOS)
  // So a libcurl avisa o detector. Aqui o pedido pode ter ido (ou voltado) pelo
  // HTTP do sistema, e o que vale e o resultado das duas vias. A falha que a
  // libcurl ja contou nao conta de novo: uma volta so viraria "sem internet".
  if (corpo || status > 0) rede_saude_nota(0, alvos[i]);
  else if (falhasDe(alvos[i]) == antes) rede_saude_nota(7, alvos[i]);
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
