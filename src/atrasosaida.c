#include "atrasosaida.h"
#include "dados.h"
#include "video.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQUIVO "atraso-saida.txt"
#define ARQ_BYTES 256

static int guardado[SOM_N], carregado, leituraOk;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { int tipo; char nome[96]; } lista[SOM_SAIDAS_MAX];
static int nLista, rotaTipo;
static unsigned geracao;

int som_grupo_tipo(int tipo) {
  switch (tipo) {
    case 2: case 9: case 24:   // alto-falante, HDMI comum, alto-falante protegido
      return SOM_TV;
    case 3: case 4: case 7: case 8: case 22: case 23: case 26: case 27: case 30:   // com fio, USB headset, Bluetooth
      return SOM_FONE;
    case 6: case 10: case 29:   // optico/SPDIF, HDMI ARC e eARC
      return SOM_SOUNDBAR;
    default:   // USB genérico, linha, dock...: não dá para saber
      return SOM_DESCONHECIDA;
  }
}

static int limitar(int ms) {
  if (ms < -VIDEO_AUDIO_ATRASO_MAX_MS) return -VIDEO_AUDIO_ATRASO_MAX_MS;
  return ms > VIDEO_AUDIO_ATRASO_MAX_MS ? VIDEO_AUDIO_ATRASO_MAX_MS : ms;
}

int som_somar(int saida, int titulo) { return limitar(saida + titulo); }

static void carregar(void) {
  if (carregado) return;
  carregado = 1;
  DadosLerEstado estado;
  char *buf = dados_ler_bytes_ate(ARQUIVO, ARQ_BYTES, NULL, &estado);
  leituraOk = estado != DADOS_LER_ERRO;
  if (!buf) return;
  char *prox;
  for (char *linha = strtok_r(buf, "\n", &prox); linha; linha = strtok_r(NULL, "\n", &prox)) {
    int g, ms;
    char extra;
    if (sscanf(linha, "%d %d%c", &g, &ms, &extra) != 2 || g <= SOM_DESCONHECIDA || g >= SOM_N ||
        ms != limitar(ms) || ms % VIDEO_AUDIO_ATRASO_PASSO_MS) continue;
    guardado[g] = ms;
  }
  free(buf);
}

int som_atraso(int grupo) {
  if (grupo <= SOM_DESCONHECIDA || grupo >= SOM_N) return 0;
  carregar();
  return guardado[grupo];
}

void som_atraso_definir(int grupo, int ms) {
  if (grupo <= SOM_DESCONHECIDA || grupo >= SOM_N) return;
  carregar();
  ms = limitar(ms);
  if (guardado[grupo] == ms) return;
  guardado[grupo] = ms;
  if (!leituraOk) return;
  char buf[ARQ_BYTES] = "";
  size_t k = 0;
  for (int g = SOM_TV; g < SOM_N; g++)
    if (guardado[g]) k += snprintf(buf + k, sizeof buf - k, "%d %d\n", g, guardado[g]);
  if (!dados_gravar(ARQUIVO, buf)) fprintf(stderr, "[audio] falha ao gravar atraso da saida\n");
}

void som_rota_definir(int tipo) {
  pthread_mutex_lock(&trava);
  if (tipo != rotaTipo) { rotaTipo = tipo; geracao++; }
  pthread_mutex_unlock(&trava);
}

// `rota` > 0 vem do sistema. Sem ela, a anterior vale enquanto o aparelho
// estiver na lista e nenhum de outro grupo tiver entrado; senão só se decide
// quando todos são do mesmo grupo.
void som_lista_definir(const int *tipos, const char *const *nomes, int n, int rota) {
  pthread_mutex_lock(&trava);
  int antes = rota > 0 ? 0 : rotaTipo, fica = 0, unico = 0, misto = 0;
  // A lista antiga ainda está intacta aqui.
  for (int i = 0; antes && nLista && i < n; i++) {
    const char *nome = nomes && nomes[i] ? nomes[i] : "";
    int j = 0;
    while (j < nLista && (lista[j].tipo != tipos[i] || strncmp(lista[j].nome, nome, sizeof lista[0].nome - 1))) j++;
    if (j == nLista && som_grupo_tipo(tipos[i]) != som_grupo_tipo(antes)) antes = 0;
  }
  nLista = 0;
  for (int i = 0; i < n && nLista < SOM_SAIDAS_MAX; i++) {
    const char *nome = nomes && nomes[i] ? nomes[i] : "";
    int j = 0;
    while (j < nLista && (lista[j].tipo != tipos[i] || strcmp(lista[j].nome, nome))) j++;
    if (j < nLista) continue;
    lista[nLista].tipo = tipos[i];
    snprintf(lista[nLista++].nome, sizeof lista[0].nome, "%s", nome);
    if (tipos[i] == antes) fica = 1;
    if (!unico) unico = tipos[i];
    else if (som_grupo_tipo(tipos[i]) != som_grupo_tipo(unico)) misto = 1;
  }
  rotaTipo = rota > 0 ? rota : fica ? antes : misto ? 0 : unico;
  geracao++;
  pthread_mutex_unlock(&trava);
}

int som_rota(void) {
  pthread_mutex_lock(&trava);
  int t = rotaTipo;
  pthread_mutex_unlock(&trava);
  return t;
}

int som_grupo_atual(void) { return som_grupo_tipo(som_rota()); }

int som_lista(int i, int *tipo, char *nome, size_t n) {
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nLista) {
    if (tipo) *tipo = lista[i].tipo;
    if (nome && n) snprintf(nome, n, "%s", lista[i].nome);
  }
  int total = nLista;
  pthread_mutex_unlock(&trava);
  return total;
}

unsigned som_geracao(void) {
  pthread_mutex_lock(&trava);
  unsigned g = geracao;
  pthread_mutex_unlock(&trava);
  return g;
}
