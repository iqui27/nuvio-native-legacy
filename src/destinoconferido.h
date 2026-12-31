// O DESTINO QUE A VERIFICACAO DAS FONTES JA VIU, ate o player abrir.
//
// A sonda segue o redirecionamento do link do addon ate o CDN e jogava o
// endereco fora: o Media3 repetia o mesmo caminho antes do primeiro byte. Aqui
// ele espera a abertura ou o preparo da MESMA URL, com os mesmos cabecalhos, e
// sai uma vez so. Vale 60 s, o prazo do link na folha. So em memoria: o
// endereco carrega token e nunca vai ao log.
#ifndef NV_DESTINOCONFERIDO_H
#define NV_DESTINOCONFERIDO_H
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DESTINO_VAGAS 4   // a conferencia paralela verifica ate 3 de uma vez
#define DESTINO_VALE_MS 60000u

typedef struct { char *url, *cab, *fim; uint64_t em; } DestinoConferido;
static DestinoConferido destinoVagas[DESTINO_VAGAS];
static pthread_mutex_t destinoTrava = PTHREAD_MUTEX_INITIALIZER;

static void destinoSoltar(DestinoConferido *d) {
  free(d->url); free(d->cab); free(d->fim);
  memset(d, 0, sizeof *d);
}
static void destinoGuardar(const char *url, const char *fim, const char *cab, uint64_t agora) {
  DestinoConferido novo = {0}, *vaga = &destinoVagas[0];
  if (!url || !*url || !fim || !*fim || !strcmp(url, fim)) return;
  novo.url = strdup(url); novo.fim = strdup(fim); novo.cab = strdup(cab ? cab : ""); novo.em = agora;
  if (!novo.url || !novo.fim || !novo.cab) { destinoSoltar(&novo); return; }
  pthread_mutex_lock(&destinoTrava);
  for (int i = 0; i < DESTINO_VAGAS; i++) {
    DestinoConferido *d = &destinoVagas[i];
    if (d->url && !strcmp(d->url, url) && !strcmp(d->cab, novo.cab)) { vaga = d; break; }
    if (!d->url ? vaga->url != NULL : vaga->url && d->em < vaga->em) vaga = d;
  }
  destinoSoltar(vaga);
  *vaga = novo;
  pthread_mutex_unlock(&destinoTrava);
}
static void destinoEsquecer(const char *url) {
  if (!url || !*url) return;
  pthread_mutex_lock(&destinoTrava);
  for (int i = 0; i < DESTINO_VAGAS; i++)
    if (destinoVagas[i].url && !strcmp(destinoVagas[i].url, url)) destinoSoltar(&destinoVagas[i]);
  pthread_mutex_unlock(&destinoTrava);
}
// Quem recebe solta com free. NULL = nada conferido ha pouco para esta URL.
static char *destinoTomar(const char *url, const char *cab, uint64_t agora) {
  char *fim = NULL;
  pthread_mutex_lock(&destinoTrava);
  for (int i = 0; i < DESTINO_VAGAS; i++) {
    DestinoConferido *d = &destinoVagas[i];
    if (!d->url) continue;
    int vale = agora >= d->em && agora - d->em < DESTINO_VALE_MS;
    if (vale && (!url || strcmp(d->url, url) || strcmp(d->cab, cab ? cab : ""))) continue;
    if (vale) { fim = d->fim; d->fim = NULL; }
    destinoSoltar(d);
  }
  pthread_mutex_unlock(&destinoTrava);
  return fim;
}
#endif
