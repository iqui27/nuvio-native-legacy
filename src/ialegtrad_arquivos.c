#include "ialegtrad_arquivos.h"
#ifdef TRAD_CACHE
#include "dados.h"
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

// A exclusao pode vir com a trava de perfis tomada. Nunca esperar travaTrad
// aqui: o tradutor consulta o perfil ao validar o consentimento.
static pthread_mutex_t arquivos = PTHREAD_MUTEX_INITIALIZER;
static unsigned geracao;

unsigned ialegtrad_cache_geracao(void) {
  pthread_mutex_lock(&arquivos);
  unsigned atual = geracao;
  pthread_mutex_unlock(&arquivos);
  return atual;
}

int ialegtrad_cache_travar(unsigned esperada) {
  pthread_mutex_lock(&arquivos);
  if (esperada == geracao) return 1;
  pthread_mutex_unlock(&arquivos);
  return 0;
}

void ialegtrad_cache_destravar(void) {
  pthread_mutex_unlock(&arquivos);
}

static int arquivoSerieTraducao(const char *nome) {
  size_t n;
  if (strncmp(nome, "ialeg-serie-", 12)) return 0;
  n = strlen(nome);
  if (n > 4 && !strcmp(nome + n - 4, ".tmp")) n -= 4;
  return n > 12 + 4 && !strcmp(nome + n - 4, ".txt");
}

void ialegtrad_cache_esquecer(void) {
  pthread_mutex_lock(&arquivos);
  geracao++; // um lote em voo nao pode recriar os arquivos depois da limpeza
  for (int i = 0; i < TRAD_SLOTS; i++) {
    char nome[32];
    snprintf(nome, sizeof nome, TRAD_ARQUIVO, i);
    dados_apagar(nome);
  }
  // As escolhas por serie tambem sao privadas da conta/perfil. Elas tem um
  // hash depois de "-pN", entao a varredura generica por sufixo nao as acha.
  const char *pasta = dados_dir();
  DIR *d = pasta && *pasta ? opendir(pasta) : NULL;
  if (d) {
    struct dirent *e;
    while ((e = readdir(d)) != NULL)
      if (arquivoSerieTraducao(e->d_name)) dados_apagar(e->d_name);
    closedir(d);
  }
  pthread_mutex_unlock(&arquivos);
}
#endif
