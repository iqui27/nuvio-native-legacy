// Adapt the offline fixtures' existing in-memory or disk doubles to the
// profile readers. Tests of locking and recovery link the real dados.c.
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "../src/dados.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

__attribute__((weak)) char *dados_ler(const char *nome) {
  (void)nome;
  return NULL;
}

__attribute__((weak)) char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  (void)dst;
  (void)tam;
  (void)nome;
  return NULL;
}

char *dados_ler_bytes(const char *nome, size_t *tam, DadosLerEstado *estado) {
  if (tam) *tam = 0;
  char caminho[600];
  if (estado) *estado = DADOS_LER_AUSENTE;
  if ((strncmp(nome, "fileirasui", 10) && strncmp(nome, "diario-revog-", 13)) ||
      !dados_caminho(caminho, sizeof caminho, nome)) {
    char *txt = dados_ler(nome);
    if (txt && estado) *estado = DADOS_LER_OK;
    if (txt && tam) *tam = strlen(txt);
    return txt;
  }

  FILE *f = fopen(caminho, "rb");
  if (!f) {
    if (errno != ENOENT && estado) *estado = DADOS_LER_ERRO;
    return NULL;
  }
  char *txt = NULL;
  struct stat st;
  if (fstat(fileno(f), &st) == 0 && S_ISREG(st.st_mode) && fseek(f, 0, SEEK_END) == 0) {
    long n = ftell(f);
    if (n >= 0 && (uintmax_t)n < SIZE_MAX && fseek(f, 0, SEEK_SET) == 0) {
      txt = malloc((size_t)n + 1);
      if (txt) {
        if (fread(txt, 1, (size_t)n, f) == (size_t)n && !ferror(f)) {
          txt[n] = 0;
          if (tam) *tam = (size_t)n;
        }
        else { free(txt); txt = NULL; }
      }
    }
  }
  fclose(f);
  if (estado) *estado = txt ? DADOS_LER_OK : DADOS_LER_ERRO;
  return txt;
}

char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  return dados_ler_bytes(nome, NULL, estado);
}

int dados_lote_executar(int (*fn)(void *), void *contexto) {
  return fn ? fn(contexto) : 0;
}

int dados_lote_tentar(int (*fn)(void *), void *contexto) {
  return dados_lote_executar(fn, contexto);
}

__attribute__((weak)) int dados_gravar_lote(const DadosGravacao *gravacoes, int n) {
  for (int i = 0; i < n; i++)
    if (!dados_gravar(gravacoes[i].nome, gravacoes[i].conteudo)) return 0;
  return 1;
}

__attribute__((weak)) int dados_persistente(void) { return 1; }
__attribute__((weak)) void dados_sincronizar_logo(void) {}
