#define SDL_MAIN_HANDLED
#include "../src/addons.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Stream fazerPendente(const char *nzb, const char *arq, unsigned long long bytes) {
  Stream s;
  memset(&s, 0, sizeof s);
  snprintf(s.nzbUrl, sizeof s.nzbUrl, "%s", nzb);
  snprintf(s.arquivo, sizeof s.arquivo, "%s", arq);
  s.tamanhoBytes = bytes;
  s.usenet = 1;
  s.usenetPonte = STREAM_USENET_GENERICA;
  return s;
}

static Stream fazerTocavel(const char *url, const char *arq, unsigned long long bytes) {
  Stream s;
  memset(&s, 0, sizeof s);
  snprintf(s.url, sizeof s.url, "%s", url);
  snprintf(s.arquivo, sizeof s.arquivo, "%s", arq);
  s.tamanhoBytes = bytes;
  s.usenet = 1;
  s.usenetPonte = STREAM_USENET_NZBDAV;
  return s;
}

int main(void) {
  const char *nome = "Release.Ficticio.1080p.mkv";
  const unsigned long long tam = 123456789ULL;
  Stream pend = fazerPendente("https://index.test/post?id=1", nome, tam);
  Stream toc = fazerTocavel("https://bridge.test/play/Release.Ficticio.1080p.mkv", nome, tam);

  assert(stream_nzb_pendente(&pend));
  assert(!stream_nzb_pendente(&toc));
  assert(!mesmaFonte(&pend, &toc));
  assert(!mesmaFonte(&toc, &pend));

  /* Pendente com pendente ou tocavel com tocavel seguem deduplicando. */
  Stream pend2 = fazerPendente("https://index.test/post?id=2", nome, tam);
  Stream toc2 = fazerTocavel("https://bridge.test/alt-id/play/Release.Ficticio.1080p.mkv", nome, tam);
  assert(mesmaFonte(&pend, &pend2));
  assert(mesmaFonte(&toc, &toc2));

  /* Caso 1: lista inicial tem variante pendente nzbUrl e ID alternativo traz URL tocavel. */
  Stream *lista = malloc(sizeof *lista);
  assert(lista);
  lista[0] = pend;
  int n = 1;
  IdsExtras x = {0};
  x.l = malloc(sizeof *x.l);
  assert(x.l);
  x.l[0] = toc;
  x.n = 1;
  int novos = idsExtrasJuntar(&x, &lista, &n);
  assert(novos == 1 && n == 2);
  assert(stream_nzb_pendente(&lista[0]) && !lista[0].url[0]);
  assert(!stream_nzb_pendente(&lista[1]) && !strcmp(lista[1].url, toc.url));

  /* A publicacao descarta pendentes mas conserva ao menos a variante tocavel. */
  int publicadas = 0;
  for (int i = 0; i < n; i++) {
    if (!stream_nzb_pendente(&lista[i]) && lista[i].url[0]) publicadas++;
  }
  assert(publicadas == 1);
  free(lista);

  /* Caso 2: lista inicial ja tinha tocavel e ID alternativo traz pendente -> tocavel preservada. */
  lista = malloc(sizeof *lista);
  assert(lista);
  lista[0] = toc;
  n = 1;
  x.l = malloc(sizeof *x.l);
  assert(x.l);
  x.l[0] = pend;
  x.n = 1;
  novos = idsExtrasJuntar(&x, &lista, &n);
  assert(novos == 1 && n == 2 && !strcmp(lista[0].url, toc.url));
  free(lista);

  puts("addons_usenet_extras: PASS");
  return 0;
}
