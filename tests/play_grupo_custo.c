// Custo de avançar quando muitas versões usam o mesmo grupo de episódios.
// Compilar no lugar de streams.c, com NV_STREAMS_LG em 0 e 1. Ver tools/play-lab/grupo.
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../src/dados.h"
#include "../src/fonteregra.h"

// A consulta da versão acontece antes até de um acerto no cache de grupo.
// Contar apenas as consultas feitas por streams.c no fio deste teste.
#ifndef NV_GRUPO_SO_TEMPO
static _Thread_local unsigned leiturasGrupo;
static unsigned versaoContada(void) {
  leiturasGrupo++;
  return fonteregra_versao();
}
#define fonteregra_versao versaoContada
#endif
#include "../src/streams.c"
#undef fonteregra_versao

#ifdef NDEBUG
#error "O teste depende das asserções"
#endif

static int64_t cpuNanos(void) {
  struct timespec ts;
  assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0);
  return (int64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

static void itemGrupo(Stream *s, int indice, int ep, int mp4) {
  memset(s, 0, sizeof *s);
  strcpy(s->provedor, "Teste");
  strcpy(s->rotulo, "Teste 2160p");
  strcpy(s->bingeGroup, "teste|2160p");
  snprintf(s->url, sizeof s->url, "https://exemplo.invalid/v/%d/%d.%s", ep, indice, mp4 ? "mp4" : "mkv");
  snprintf(s->arquivo, sizeof s->arquivo, "Serie.S01E%02d.2160p.WEB-DL.HEVC-TST.%s", ep, mp4 ? "mp4" : "mkv");
  s->altura = 2160;
  s->arquivoReal = 1;
  s->mp4 = mp4;
  s->fileIdx = -1;
}

static void custoGrupo(int total, int modo) {
  const char *modos[] = {"mkv", "mp4", "vizinho", "misto"};
  Stream *v = calloc((size_t)total, sizeof *v);
  assert(v);
  // Em "vizinho", só o último pertence ao episódio pedido. Em "misto",
  // só o último é MP4. A LG pode vetar os MKV nesse segundo caso.
  for (int i = 0; i < total; i++)
    itemGrupo(&v[i], i, modo == 2 && i < total - 1 ? 1 : 2,
              modo == 1 || (modo == 3 && i == total - 1));
  Stream anterior;
  itemGrupo(&anterior, 0, 1, modo == 1);
  fontepref_tocando("tt3000781:1:1", &anterior);
  stream_definir_alvo("tt3000781:1:2");
  stream_definir_lista(v, total);
  free(v);
  assert(stream_n() == total);
  int esperado = modo == 2 || (modo == 3 && lgMp4Primeiro()) ? total - 1 : 0;
#ifndef NV_GRUPO_SO_TEMPO
  leiturasGrupo = 0;
#endif
  int64_t inicio = cpuNanos();
  int achou = fontepref_binge_tocando("tt3000781:1:2");
  int64_t custo = cpuNanos() - inicio;
#ifdef NV_GRUPO_SO_TEMPO
  printf("GRUPO,%d,%s,%d,%d,,%" PRId64 "\n", NV_STREAMS_LG, modos[modo], total, achou, custo);
#else
  unsigned consultas = leiturasGrupo;
  printf("GRUPO,%d,%s,%d,%d,%u,%" PRId64 "\n", NV_STREAMS_LG, modos[modo], total, achou, consultas, custo);
#endif
  fflush(stdout);
  assert(achou == esperado);
#if !defined(NV_GRUPO_SO_TEMPO) && !defined(NV_CUSTO_REFERENCIA)
  unsigned candidatas = modo == 2 ? 1u : (unsigned)total;
  unsigned limite = candidatas + (lgMp4Primeiro() && modo != 1 ? (unsigned)total : 0u);
  assert(consultas == limite);
#endif
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  char nome[1024];
  int len = snprintf(nome, sizeof nome, "%s/ajustes.txt", dir);
  assert(len > 0 && (size_t)len < sizeof nome);
  FILE *f = fopen(nome, "wx");
  assert(f);
  fputs("escolherFonteManual 1\nfontePrioridadeLocal 0\nfonteHdrLocal 0\ndolbyVision 0\ndvMkvLocal 0\n", f);
  assert(!fclose(f));
  ajustes_dir(dir);
  stream_definir_tela(1, 1);
  streamfit_limpar();
  assert(!ajustes_fonte_manual() && ajustes_fonte_hdr() == 0 && ajustes_dolby_vision());
  assert(lgMp4Primeiro() == NV_STREAMS_LG);
  fontepref_definir_perfil(1);
  fontepref_configurar(1, 0, 1, 1);
  const int quantidades[] = {4, 16, 64, 128};
  for (size_t k = 0; k < sizeof quantidades / sizeof *quantidades; k++)
    for (int modo = 0; modo < 4; modo++) custoGrupo(quantidades[k], modo);
  return 0;
}
