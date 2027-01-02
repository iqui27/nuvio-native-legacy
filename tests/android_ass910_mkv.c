// #910: o Android passa o TrackNumber real do Matroska (Format.id) ao mkvass.
// Este harness serve um MKV sintetico por "Range" local e prova que a trilha 6
// — nao o ordinal da lista — entrega ASS com posicao e cues simultaneos.
#include "mkvass.h"
void ialegtrad_alimentar(const char *c, const char *i, double d) { (void)c; (void)i; (void)d; }
#include "legenda.h"
#include "dados.h"
#include <assert.h>
int xtream_url_limitada(const char *url) { (void)url; return 0; }
#ifdef NV_ANDROID
const char *nv_android_cache_dir(void) { return ""; }
int nv_android_cache_name(const char *n) { (void)n; return 0; }
void nv_android_cache_touch(const char *p) { (void)p; }
#endif
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <unistd.h>
#include <math.h>

static const char *arquivo;
static char esperado[512] = "https://example.test/ass910.mkv";
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int pedidos, pedidosComCabecalho;

char *rede_baixar(const char *url, int s) { (void)url; (void)s; return NULL; }
char *rede_baixar_bin(const char *url, int s, long *n) { (void)url; (void)s; (void)n; return NULL; }
const char *rede_url_publica(const char *url, char *dst, unsigned tam) {
  (void)url; snprintf(dst, tam, "local"); return dst;
}
long rede_corte_host(const char *url) { (void)url; return 0; }
int rede_resto_recusado(void) { return 0; }
static char cabecalhosAtuais[256] = "Referer: https://addon.test/fonte\nUser-Agent: NuvioAss910\n";
static volatile int liberarRanges;
const char *video_cabecalhos(void) { return cabecalhosAtuais; }
static char *lerTrecho(const char *url, int s, long long ini, long long fim, long *tam,
                       int *status, int *erro, char *final, unsigned tamFinal) {
  FILE *f; char *p; long n;
#ifdef NV_ANDROID
  while (!liberarRanges) usleep(1000);
#endif
  (void)s; *tam = 0;
  if (status) *status = 0;
  if (erro) *erro = 0;
  if (final && tamFinal) snprintf(final, tamFinal, "%s", url);
  pthread_mutex_lock(&trava);
  pedidos++;
  assert(!strcmp(url, esperado));
  pthread_mutex_unlock(&trava);
  f = fopen(arquivo, "rb"); assert(f);
  fseek(f, 0, SEEK_END); n = ftell(f);
  if (ini >= n) { fclose(f); return NULL; }
  if (fim >= n) fim = n - 1;
  n = fim - ini + 1;
  p = malloc((size_t)n); assert(p);
  fseek(f, ini, SEEK_SET);
  assert(fread(p, 1, (size_t)n, f) == (size_t)n);
  fclose(f); *tam = n; if (status) *status = 206; return p;
}
char *rede_baixar_trecho_st(const char *url, int s, long long ini, long long fim, long *tam,
                            int *status, int *erro, char *final, unsigned tamFinal) {
  return lerTrecho(url, s, ini, fim, tam, status, erro, final, tamFinal);
}
char *rede_baixar_trecho_st_cab(const char *url, int s, const char *const *cabecalhos,
                                long long ini, long long fim, long *tam,
                                int *status, int *erro, char *final, unsigned tamFinal) {
#ifdef NV_ANDROID
  int i, referer = 0, agente = 0, range = 0;
  for (i = 0; cabecalhos && cabecalhos[i]; i++) {
    if (!strcmp(cabecalhos[i], "Referer: https://addon.test/fonte")) referer = 1;
    if (!strcmp(cabecalhos[i], "User-Agent: NuvioAss910")) agente = 1;
    if (!strncasecmp(cabecalhos[i], "Range:", 6)) range = 1;
  }
  assert(referer && agente && !range);
  pedidosComCabecalho++;
#else
  (void)cabecalhos;
#endif
  return lerTrecho(url, s, ini, fim, tam, status, erro, final, tamFinal);
}

static void esperarCompleto(void) {
  int i;
  for (i = 0; mkvass_estado() != MKVASS_COMPLETO && i < 2000; i++) usleep(10000);
  assert(mkvass_estado() == MKVASS_COMPLETO);
}
static void parar(void) {
  int i;
  mkvass_parar();
  for (i = 0; mkvass_ocupado() && i < 2000; i++) usleep(10000);
  assert(!mkvass_ocupado());
}

int main(int argc, char **argv) {
  LegendaCue cue[LEGENDA_SIMULTANEAS];
  int n, i, dialogo = -1, placa = -1;
  assert(argc == 2);
  arquivo = argv[1];
  dados_iniciar(".");

  /* A chamada e por TrackNumber. A faixa 3 e uma legenda errada anterior no
   * arquivo; se o indice da lista do Media3 virar ordinal, ela aparece aqui. */
  mkvass_iniciar(esperado, 6);
  snprintf(cabecalhosAtuais, sizeof cabecalhosAtuais,
           "Referer: https://outra-fonte.test/\nUser-Agent: FonteTrocada\n");
  liberarRanges = 1;
  esperarCompleto();
  n = legenda_cues(1.60, 0, cue, LEGENDA_SIMULTANEAS);
  assert(n == 2);
  for (i = 0; i < n; i++) {
    assert(!strstr(cue[i].texto, "{\\pos") && !strstr(cue[i].texto, "\\pos"));
    if (strstr(cue[i].texto, "Hello")) dialogo = i;
    if (strstr(cue[i].texto, "SIGN SONG")) placa = i;
    assert(!strstr(cue[i].texto, "WRONG TRACK"));
  }
  assert(dialogo >= 0 && placa >= 0);
  assert(strchr(cue[dialogo].texto, '\n') != NULL);
  assert(fabs(cue[placa].posX - 640.0) < 0.5 && fabs(cue[placa].posY - 100.0) < 0.5);
  assert(fabs(cue[placa].resX - 1280.0) < 0.5 && fabs(cue[placa].resY - 720.0) < 0.5);
  parar();
#ifdef NV_ANDROID
  assert(pedidosComCabecalho == pedidos && pedidos > 0);
  printf("android_ass910_mkv_android: cabecalhos em %d/%d Ranges; trilha 6, 2 cues simultaneos, posicao e texto limpos ok\n",
         pedidosComCabecalho, pedidos);
#else
  (void)pedidosComCabecalho;
  printf("android_ass910_mkv: trilha 6, %d Ranges, 2 cues simultaneos, posicao e texto limpos ok\n", pedidos);
#endif
  return 0;
}
