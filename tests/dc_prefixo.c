#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/experimental/dc_prefixo.h"

// Para o produtor entre a escrita real e a publicação, sem depender de sleeps.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mudou = PTHREAD_COND_INITIALIZER;
static int pausar, gravou, curta;

static ssize_t escrita(int fd, const void *dados, size_t tam, off_t inicio) {
  ssize_t n = pwrite(fd, dados, curta ? tam - 1 : tam, inicio);
  pthread_mutex_lock(&trava);
  gravou = 1;
  pthread_cond_signal(&mudou);
  while (pausar) pthread_cond_wait(&mudou, &trava);
  pthread_mutex_unlock(&trava);
  return n;
}

#define pwrite escrita
#include "../src/experimental/dc_prefixo.c"
#undef pwrite

static DcResultado resultado;

static void *produtor(void *arg) {
  resultado = dc_prefixo_gravar(arg, "efgh", 4);
  return NULL;
}

static void concorrencia(int cancelar) {
  FILE *f = tmpfile();
  DcPrefixo p;
  pthread_t fio;
  char buf[8];
  assert(f && dc_prefixo_iniciar(&p, fileno(f), 8));
  assert(dc_prefixo_ler(&p, 0, buf, 1) == DC_FORA);
  assert(dc_prefixo_gravar(&p, "abcd", 4) == DC_OK);
  pausar = 1;
  gravou = 0;
  assert(!pthread_create(&fio, NULL, produtor, &p));
  pthread_mutex_lock(&trava);
  while (!gravou) pthread_cond_wait(&mudou, &trava);
  pthread_mutex_unlock(&trava);

  assert(dc_prefixo_ler(&p, 0, buf, 4) == DC_OK && !memcmp(buf, "abcd", 4));
  assert(dc_prefixo_ler(&p, 3, buf, 2) == DC_FORA);
  assert(dc_prefixo_ler(&p, 4, buf, 4) == DC_FORA);
  assert(dc_prefixo_ler(&p, 800000, buf, 1) == DC_FORA);
  assert(dc_prefixo_ler(&p, INT64_MAX, buf, 2) == DC_FORA);
  assert(dc_prefixo_ler(&p, -1, buf, 1) == DC_FORA);
  assert(dc_prefixo_ler(&p, 1, buf, SIZE_MAX) == DC_FORA);
  if (cancelar) dc_prefixo_cancelar(&p);

  pthread_mutex_lock(&trava);
  pausar = 0;
  pthread_cond_signal(&mudou);
  pthread_mutex_unlock(&trava);
  assert(!pthread_join(fio, NULL));
  if (cancelar) {
    assert(resultado == DC_CANCELADO && p.publicado == 4);
    assert(dc_prefixo_ler(&p, 0, buf, 1) == DC_CANCELADO);
    assert(dc_prefixo_gravar(&p, "x", 1) == DC_CANCELADO);
  } else {
    assert(resultado == DC_OK);
    assert(dc_prefixo_ler(&p, 3, buf, 5) == DC_OK && !memcmp(buf, "defgh", 5));
    assert(dc_prefixo_ler(&p, 0, buf, 8) == DC_OK && !memcmp(buf, "abcdefgh", 8));
    assert(dc_prefixo_gravar(&p, "x", 1) == DC_FORA);
    assert(lseek(fileno(f), 0, SEEK_CUR) == 0);
    assert(!ftruncate(fileno(f), 2));
    assert(dc_prefixo_ler(&p, 0, buf, 8) == DC_ERRO);
    assert(dc_prefixo_ler(&p, 0, buf, 1) == DC_ERRO);
  }
  dc_prefixo_destruir(&p);
  fclose(f);
}

int main(void) {
  alarm(15);
  concorrencia(0);
  concorrencia(1);
  FILE *f = tmpfile();
  DcPrefixo p;
  char buf[4];
  assert(f && dc_prefixo_iniciar(&p, fileno(f), INT64_C(35) << 30));
  curta = 1;
  assert(dc_prefixo_gravar(&p, "abcd", 4) == DC_ERRO && !p.publicado);
  assert(dc_prefixo_ler(&p, 0, buf, 1) == DC_ERRO);
  dc_prefixo_destruir(&p);
  fclose(f);
  puts("dc_prefixo: ok");
}
