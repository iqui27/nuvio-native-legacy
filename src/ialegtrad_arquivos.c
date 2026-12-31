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
  // O ".txt" e das n logicas: strcmp lerira o resto do ".tmp" alem dele.
  return n > 12 + 4 && !strncmp(nome + n - 4, ".txt", 4);
}

// As escolhas por serie sao "ialeg-serie-<conta em hex>-p<N>-<hash>.txt".
// A vaga N e de um perfil so neste aparelho, qualquer que seja a conta
// Trakt ligada nela — filtrar pela identidade de quem esta ativo erra o
// alvo quando as contas diferem e deixa a vaga herdada ao ser ocupada de
// novo. O marcador da vaga, "-p<N>-", e o filtro inteiro.
static int arquivoSerieDoPerfil(const char *nome, int indice) {
  if (!arquivoSerieTraducao(nome)) return 0;
  char marca[24];
  snprintf(marca, sizeof marca, "-p%d-", indice);
  return strstr(nome, marca) != NULL;
}

static void seriesEsquecer(int indice) {
  const char *pasta = dados_dir();
  DIR *d = pasta && *pasta ? opendir(pasta) : NULL;
  if (!d) return;
  struct dirent *e;
  while ((e = readdir(d)) != NULL) {
    int bate = indice < 0 ? arquivoSerieTraducao(e->d_name)
                          : arquivoSerieDoPerfil(e->d_name, indice);
    if (bate) dados_apagar(e->d_name);
  }
  closedir(d);
}

static void slotsEsquecer(void) {
  for (int i = 0; i < TRAD_SLOTS; i++) {
    char nome[32];
    snprintf(nome, sizeof nome, TRAD_ARQUIVO, i);
    dados_apagar(nome);
  }
}

void ialegtrad_cache_esquecer(void) {
  pthread_mutex_lock(&arquivos);
  geracao++; // um lote em voo nao pode recriar os arquivos depois da limpeza
  slotsEsquecer();
  // Logout e troca de conta: as escolhas por serie sao privadas e saem todas.
  seriesEsquecer(-1);
  pthread_mutex_unlock(&arquivos);
}

void ialegtrad_cache_esquecer_perfil(int indice) {
  pthread_mutex_lock(&arquivos);
  geracao++;
  slotsEsquecer();
  // Remover UM perfil nao pode apagar a escolha das outras vagas.
  seriesEsquecer(indice);
  pthread_mutex_unlock(&arquivos);
}
#endif
