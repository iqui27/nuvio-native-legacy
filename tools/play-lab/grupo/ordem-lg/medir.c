// Mesmo arquivo de produção e mesmas funções de classificação nos dois lados.
#include <assert.h>
#include <inttypes.h>
#include <time.h>
#include "dados.h"
#include "streams.c"
#include "alternativa.h"
#ifdef NDEBUG
#error "A comparação requer asserções"
#endif

enum { MAX_LG = 512, AMOSTRAS_LG = 9 };
static Stream *fontesLG;
static long entradaLG[MAX_LG], saidaLG[2][MAX_LG];
static int ordemLG[MAX_LG], casosLG;
static signed char grupoLG[MAX_LG];
static unsigned char exclLG[MAX_LG];
static uint32_t sementeLG = 20261230;

static int sortearLG(unsigned limite) {
  sementeLG = sementeLG * 1664525u + 1013904223u;
  return (int)((sementeLG >> 8) % limite);
}

static void fonteLG(int i, int altura, int mp4, int tipo, int multa) {
  Stream *s = &fontesLG[i];
  memset(s, 0, sizeof *s);
  s->altura = altura;
  s->mp4 = mp4 == 1;
  s->dolbyVision = tipo >= 3;
  if (tipo == 1 || tipo == 3) s->badges = badges_bit("v-hdr10");
  if (tipo == 2) s->badges = badges_bit("v-hdr10plus");
  if (tipo == 4) strcpy(s->descricao, "Dolby Vision dvhe.05");
  if (tipo == 5) strcpy(s->arquivo, "Serie.S01E02.dvhe.08");
  if (mp4 == 3) strcpy(s->rotulo, "Filme.mp4");
  snprintf(s->url, sizeof s->url, "https://video.invalid/%d.%s", i,
           mp4 == 3 ? "video" : mp4 ? "mp4" : "mkv");
  s->foraCache = multa & 1;
  if (multa & 2) strcpy(s->bingeGroup, "nuvio-plugin|teste|hd");
  if (multa & 4) s->tamanhoBytes = UINT64_C(4000000000);
}

static int64_t nanosLG(void) {
  struct timespec ts;
  assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0);
  return (int64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

static int compararLGListas(int total, int mascara, int inverter, int64_t *tempos) {
  const int *idx = mascara & 1 ? ordemLG : NULL;
  const signed char *grp = mascara & 2 ? grupoLG : NULL;
  const unsigned char *excl = mascara & 4 ? exclLG : NULL;
  const char *alvo = mascara & 8 ? "tt3000781:1:2" : NULL;
  int alteradas[2];
  for (int j = 0; j < 2; j++) {
    int lado = j ^ inverter;
    long *p = saidaLG[lado];
    memcpy(p, entradaLG, (size_t)total * sizeof *p);
    int64_t inicio = tempos ? nanosLG() : 0;
    alteradas[lado] = lado ? alternativaLG(fontesLG, alvo, idx, p, grp, excl, total)
                           : mp4PrimeiroNasFontes(fontesLG, alvo, idx, p, grp, excl, total);
    if (tempos) tempos[lado] = nanosLG() - inicio;
  }
  if (alteradas[0] != alteradas[1] ||
      memcmp(saidaLG[0], saidaLG[1], (size_t)total * sizeof(long))) {
    fprintf(stderr, "Divergência no caso %d, n=%d, máscara=%d\n", casosLG, total, mascara);
    abort();
  }
  casosLG++;
  return alteradas[0];
}

static void provasLG(void) {
  // Perfil 5 desce até o HDR10, mas ainda conta na posição do DV de perfil 8.
  const int tipos[] = {1, 4, 0, 1, 1, 5};
  const long esperado[] = {500, 500, 501, 503, 502, 505};
  for (int i = 0; i < 6; i++) {
    fonteLG(i, 2160, i != 0, tipos[i], 0);
    entradaLG[i] = i == 0 ? 500 : i == 1 ? 900 : 10;
  }
  assert(compararLGListas(6, 0, 0, NULL) == 5);
  assert(!memcmp(saidaLG[0], esperado, sizeof esperado));
  const int alturas[] = {0, 480, 720, 1079, 1080, 1440, 2160, 4320};
  int perm[MAX_LG];
  for (int k = 0; k < 2048; k++) {
    int total = k < 3 ? k : 2 + sortearLG(35);
    stream_definir_tela(k % 11 != 0, k % 5 != 0);
    for (int i = 0; i < total; i++) {
      int altura = k % 3 ? alturas[sortearLG(8)] : 2160;
      fonteLG(i, altura, sortearLG(4), sortearLG(6), k % 4 ? sortearLG(8) : 0);
      ordemLG[i] = i;
      perm[i] = total - 1 - i;
      int j = sortearLG((unsigned)i + 1);
      ordemLG[i] = ordemLG[j]; ordemLG[j] = i;
      grupoLG[i] = (signed char)(sortearLG(4) - 1);
      exclLG[i] = sortearLG(5) == 0;
      entradaLG[i] = k % 7 ? sortearLG(7) - 4 : -17;
    }
    // ORD(q) usa a ordem de exibição quando idx é nulo.
    exib = (k & 16) ? perm : NULL;
    compararLGListas(total, k & 15, k & 1, NULL);
    exib = NULL;
  }
  stream_definir_tela(1, 1);
}

static int porTempoLG(const void *pa, const void *pb) {
  int64_t a = *(const int64_t *)pa, b = *(const int64_t *)pb;
  return (a > b) - (a < b);
}

static void medirLG(int total, int modo) {
  const char *nome[] = {"mkv", "um_mp4", "variado", "um_mkv", "mp4"};
  const int alturas[] = {720, 1080, 2160};
  int qtd = 0;
  for (int i = 0; i < total; i++) {
    int mp4 = modo == 4 || (modo == 3 && i != total / 2) ||
              (modo == 2 && i % 3 == 1) || (modo == 1 && i == total - 1);
    int alt = modo == 2 ? alturas[(i / 3) % 3] : 2160;
    fonteLG(i, alt, mp4, (i / 2) % 6, modo == 2 ? (i / 11) % 4 : 0);
    ordemLG[i] = i;
    grupoLG[i] = modo == 2 ? (i / 13) % 2 : 0;
    exclLG[i] = modo == 2 && i % 19 == 0;
    entradaLG[i] = pontosDoAlvo(&fontesLG[i], NULL);
    qtd += mp4;
  }
  int mudancas = compararLGListas(total, 7, 0, NULL);
  int64_t serie[2][AMOSTRAS_LG];
  for (int j = 0; j < AMOSTRAS_LG; j++) {
    int64_t t[2];
    assert(compararLGListas(total, 7, j & 1, t) == mudancas);
    for (int lado = 0; lado < 2; lado++) serie[lado][j] = t[lado];
  }
  for (int lado = 0; lado < 2; lado++)
    qsort(serie[lado], AMOSTRAS_LG, sizeof(int64_t), porTempoLG);
  printf("%s,%d,%d,%d,%" PRId64 ",%" PRId64 "\n", nome[modo], total, qtd, mudancas,
         serie[0][AMOSTRAS_LG / 2], serie[1][AMOSTRAS_LG / 2]);
  fflush(stdout);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  dados_iniciar(dir);
  assert(!strcmp(dir, dados_dir()));
  char caminho[512];
  assert(snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir) < (int)sizeof caminho);
  FILE *f = fopen(caminho, "wx");
  assert(f);
  fputs("escolherFonteManual 1\nfontePrioridadeLocal 0\nfonteHdrLocal 0\ndolbyVision 0\ndvMkvLocal 0\n", f);
  assert(!fclose(f));
  ajustes_dir(dir);
  stream_definir_tela(1, 1);
  streamfit_limpar();
  assert(lgMp4Primeiro() && !exib);
  fontesLG = calloc(MAX_LG, sizeof *fontesLG);
  assert(fontesLG);
  provasLG();
  puts("modo,total,mp4,mudancas,original_cpu_ns,alternativa_cpu_ns");
  const int tamanhos[] = {16, 64, 128, 512};
  for (int i = 0; i < 4; i++)
    for (int modo = 0; modo < 5; modo++) medirLG(tamanhos[i], modo);
  fprintf(stderr, "Verificadas %d comparações com igualdade byte a byte e mesma contagem.\n", casosLG);
  free(fontesLG);
  return 0;
}
