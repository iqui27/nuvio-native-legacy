// Pergunta se ha internet durante a travada — ver redesonda.h.
#include "redesonda.h"
#include "rede.h"
#include "redesaude.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// De donos diferentes, e fora da politica de recuo de negcache.inc: uma falha
// aqui nao pode calar os pedidos de metadados.
// O terceiro e um add-on da pessoa (redesonda_extra), escrito so com noAr = 0.
#define SONDAS 3
static char extra[160], alvoExtra[160];
static const char *const alvos[SONDAS] = {
  "https://catalog.nuvio.tv/manifest.json", "https://image.tmdb.org/", alvoExtra
};
static unsigned respostas;
static struct { int noAr, usado, falhou; unsigned desde; } sonda[SONDAS];

int redesonda_origem(const char *base, char *dst, unsigned tam) {
  static const char *const casa[] = { ".local", ".lan", ".home", ".internal", ".arpa", ".localdomain", ".ts.net" };
  const char *h, *ponto;
  size_t n;
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!base || strncmp(base, "https://", 8)) return 0;
  h = base + 8;
  n = strcspn(h, "/?#");
  if (!n || 8 + n + 2 > tam || memchr(h, '@', n) || memchr(h, '[', n)) return 0;
  memcpy(dst, base, 8 + n); dst[8 + n] = 0;
  { char nome[160];
    size_t t = strcspn(dst + 8, ":");
    if (t >= sizeof nome) { dst[0] = 0; return 0; }
    memcpy(nome, dst + 8, t); nome[t] = 0;
    ponto = strrchr(nome, '.');
    // O ultimo rotulo de um endereco IPv4 e um numero; o de um dominio, nunca.
    if (!ponto || !ponto[1] || (ponto[1] >= '0' && ponto[1] <= '9')) { dst[0] = 0; return 0; }
    for (size_t i = 0; i < sizeof casa / sizeof *casa; i++) {
      size_t c = strlen(casa[i]);
      if (t > c && !strcasecmp(nome + t - c, casa[i])) { dst[0] = 0; return 0; }
    } }
  dst[8 + n] = '/'; dst[9 + n] = 0;
  return 1;
}

unsigned redesonda_respostas(void) { return __atomic_load_n(&respostas, __ATOMIC_ACQUIRE); }
int redesonda_extra_falhou(void) { return __atomic_exchange_n(&sonda[2].falhou, 0, __ATOMIC_ACQ_REL); }
void redesonda_extra(const char *origem) {
  strncpy(extra, origem ? origem : "", sizeof extra - 1);
}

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
  if (corpo || status > 0) __atomic_add_fetch(&respostas, 1, __ATOMIC_ACQ_REL);
  __atomic_store_n(&sonda[i].falhou, !corpo && status <= 0, __ATOMIC_RELEASE);
  free(corpo);
  __atomic_store_n(&sonda[i].noAr, 0, __ATOMIC_RELEASE);
  return NULL;
}

void redesonda_passo(unsigned agora) {
  for (int i = 0; i < SONDAS; i++) {
    pthread_t t;
    if (__atomic_load_n(&sonda[i].noAr, __ATOMIC_ACQUIRE) ||
        (sonda[i].usado && agora - sonda[i].desde < REDESONDA_CADENCIA_MS)) continue;
    if (i == 2) {
      if (!extra[0]) continue;
      memcpy(alvoExtra, extra, sizeof alvoExtra);
    }
    sonda[i].usado = 1; sonda[i].desde = agora;
    __atomic_store_n(&sonda[i].noAr, 1, __ATOMIC_RELEASE);
    if (pthread_create(&t, NULL, perguntar, (void *)(size_t)i) == 0) pthread_detach(t);
    else __atomic_store_n(&sonda[i].noAr, 0, __ATOMIC_RELEASE);
  }
}
