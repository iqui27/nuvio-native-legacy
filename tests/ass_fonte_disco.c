#include "assrender.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falharFclose;

int nvtest_fclose(FILE *f) {
  int rc = fclose(f);
  if (falharFclose) {
    falharFclose = 0;
    errno = ENOSPC;
    return EOF;
  }
  return rc;
}

static void gravarDireto(const char *caminho, const char *texto) {
  FILE *f = fopen(caminho, "wb");
  assert(f != NULL);
  assert(fwrite(texto, 1, strlen(texto), f) == strlen(texto));
  assert(fclose(f) == 0);
}

static void conteudoIgual(const char *caminho, const char *esperado) {
  char lido[64] = "";
  FILE *f = fopen(caminho, "rb");
  assert(f != NULL);
  assert(fread(lido, 1, sizeof lido - 1, f) == strlen(esperado));
  assert(fclose(f) == 0);
  assert(!strcmp(lido, esperado));
}

int main(int argc, char **argv) {
  char alvo[600], tmp[616];
  assert(argc == 2);
  snprintf(alvo, sizeof alvo, "%s/fonte.ttf", argv[1]);
  snprintf(tmp, sizeof tmp, "%s.tmp", alvo);
  gravarDireto(alvo, "fonte-valida");

  falharFclose = 1;
  assert(assrender_gravar_arquivo_atomico(alvo, "fonte-corrompida", 16) == 0);
  conteudoIgual(alvo, "fonte-valida");
  assert(access(tmp, F_OK) != 0);
  puts("ok  fclose com ENOSPC nao substitui fonte valida");

  assert(assrender_gravar_arquivo_atomico(alvo, "fonte-nova", 10) == 1);
  conteudoIgual(alvo, "fonte-nova");
  assert(access(tmp, F_OK) != 0);
  puts("ok  escrita sem erro publica arquivo novo");
  puts("ass_fonte_disco: PASS");
  return 0;
}
