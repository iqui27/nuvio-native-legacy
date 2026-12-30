// tests/xtepg.sh: a fila da grade curta do Xtream contra um painel FALSO que
// devolve 429 acima de PAINEL_MAX pedidos por segundo (o que a TCL do dono
// mediu: "50 pedido(s) ... 6 falha(s) (ultimo HTTP 429)").
#include "stub_perfisessao.h"
#include "../src/xtepg.c"
#include <assert.h>
#include <time.h>
#define PAINEL_MAX 2           // pedidos por janela de 1 s
static pthread_mutex_t pt = PTHREAD_MUTEX_INITIALIZER;
static double hist[4096]; static int nHist, n429, nOk, emVoo, maxVoo, comRetry;
static double agoraS(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec / 1e9;
}
static void pausaMs(long ms) {
  struct timespec t = {ms / 1000, (ms % 1000) * 1000000L};
  nanosleep(&t, NULL);
}
int xtream_e_id(const char *id) { return id && !strncmp(id, "xtream:", 7); }
static int ra;
int xtream_ultimo_retry_after(void) { return ra; }
static int painelLimitado(void) {
  double t = agoraS();
  int i, janela = 0;
  pthread_mutex_lock(&pt);
  if (++emVoo > maxVoo) maxVoo = emVoo;
  for (i = 0; i < nHist; i++) if (t - hist[i] < 1.0) janela++;
  hist[nHist++ % 4096] = t;
  pthread_mutex_unlock(&pt);
  pausaMs(30);
  pthread_mutex_lock(&pt); emVoo--; pthread_mutex_unlock(&pt);
  // Garante uma recusa mesmo se o host atrasar o terceiro pedido.
  if (nHist == 3 || janela >= PAINEL_MAX) {
    n429++;
    ra = (n429 % 2) ? 1 : 0;     // metade com Retry-After: 1, metade sem
    if (ra) comRetry++;
    return 429;
  }
  ra = 0;
  nOk++;
  return 200;
}

// A partir do canal 299, o painel segura uma resposta por vez. Assim o
// teste escolhe o que ja esta em voo sem depender do escalonador ou do 429.
static pthread_cond_t painel = PTHREAD_COND_INITIALIZER;
static int bloqueado;

int xtream_epg_curto(const char *id, XtreamProg *out, int cap, int *st) {
  int canal = atoi(id + 7);
  if (canal < 299) {
    *st = painelLimitado();
    if (*st != 200) return -1;
  } else {
    pthread_mutex_lock(&pt);
    assert(!bloqueado);
    bloqueado = canal;
    pthread_cond_broadcast(&painel);
    while (bloqueado) pthread_cond_wait(&painel, &pt);
    pthread_mutex_unlock(&pt);
    *st = 200;
  }
  snprintf(out[0].titulo, sizeof out[0].titulo, "Programa de %s", id);
  out[0].ini = time(NULL) - 60; out[0].fim = time(NULL) + 3600;
  (void)cap;
  return 1;
}

static void esperar(int canal) {
  struct timespec ate;
  clock_gettime(CLOCK_REALTIME, &ate);
  ate.tv_sec += 5;
  pthread_mutex_lock(&pt);
  while (!bloqueado) {
    int r = pthread_cond_timedwait(&painel, &pt, &ate);
    assert(r == 0 || bloqueado);
  }
  if (bloqueado != canal) fprintf(stderr, "esperado %d, em voo %d\n", canal, bloqueado);
  assert(bloqueado == canal);
  pthread_mutex_unlock(&pt);
}

static void soltar(void) {
  pthread_mutex_lock(&pt);
  bloqueado = 0;
  pthread_cond_broadcast(&painel);
  pthread_mutex_unlock(&pt);
}

static void prioridade(int emCurso, int foco) {
  char id[24];
  xtepg_limpar();
  xtepg_querer("xtream:299");
  esperar(299);
  for (int i = 300; i <= 304; i++) {
    snprintf(id, sizeof id, "xtream:%d", i);
    xtepg_querer(id);
    if (i == emCurso) { soltar(); esperar(i); }
  }
  if (foco) {
    xtepg_priorizar("xtream:302");
    soltar();
    esperar(302);
  }
  soltar();
  esperar(304);
  soltar();
  esperar(303);  // a resposta do 304 ja foi publicada
  xtepg_passo();
  assert(xtepg_tem("xtream:304"));
  assert(xtepg_tem("xtream:300") == (emCurso == 300));
  assert(xtepg_tem("xtream:301") == (emCurso == 301));
  assert(xtepg_tem("xtream:302") == foco);
  xtepg_limpar();  // descarta os pendentes antes de soltar o ultimo
  soltar();
}

int main(void) {
  char id[24];
  int i, k, prontos = 0;
  double t0 = agoraS();
  // 20 canais de uma vez, como o guia rolando.
  for (i = 0; i < 20; i++) { snprintf(id, sizeof id, "xtream:%d", 100 + i); xtepg_querer(id); }
  for (k = 0; k < 600 && prontos < 20; k++) {
    pausaMs(100);
    xtepg_passo();
    for (prontos = 0, i = 0; i < 20; i++) { snprintf(id, sizeof id, "xtream:%d", 100 + i); prontos += xtepg_tem(id); }
  }
  printf("prontos %d/20 em %.1f s | 200=%d 429=%d (com Retry-After %d) | max em voo %d | falhas %d\n",
         prontos, agoraS() - t0, nOk, n429, comRetry, maxVoo, logFalhas);
  assert(prontos == 20);              // todos chegam, mesmo com o painel recusando
  assert(logFalhas == 0);             // 429 nao vira falha: volta para a fila
  assert(maxVoo == 1);                // um pedido por vez
  assert(n429 >= 1 && n429 <= 3);     // o ritmo se ajusta: poucos 429, nao uma rajada
  assert(log429 == n429 && comRetry > 0);
  // CACHE: pedir de novo nao vai ao painel.
  { int antes = nOk + n429;
    for (i = 0; i < 20; i++) { snprintf(id, sizeof id, "xtream:%d", 100 + i); xtepg_querer(id); }
    pausaMs(800); xtepg_passo();
    assert(nOk + n429 == antes); }
  // A prioridade (foco explicito ou ultimo pedido) vale so entre pendentes.
  prioridade(0, 0);
  prioridade(300, 0);
  prioridade(301, 0);
  prioridade(0, 1);
  puts("xtepg: tudo ok");
  return 0;
}
