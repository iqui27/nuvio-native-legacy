#include "diario.h"
#include <assert.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>

// A exportacao opera sobre o lote do chamador. Qualquer acesso a conta ou
// armazenamento do app durante a exportacao e um erro neste teste.
int perfis_ativo(void) { abort(); }
char *dados_ler(const char *nome) { (void)nome; abort(); }
int dados_gravar(const char *nome, const char *valor) { (void)nome; (void)valor; abort(); }
int dados_apagar(const char *nome) { (void)nome; abort(); }
void diario_nomes_gravar(void) { abort(); }

static void exportarVazios(void) {
  assert(diario_exportar_csv("vazio.csv", NULL, 0));
  assert(diario_exportar_json("vazio.json", NULL, 0));
  assert(!diario_exportar_csv("invalido.csv", NULL, 1));
  assert(!diario_exportar_json("invalido.json", NULL, 1));
  assert(!diario_exportar_csv(NULL, NULL, 0));
  assert(!diario_exportar_json("", NULL, 0));
}

static void exportarAmostra(void) {
  const DiarioEntrada filme = {
    .id = "tt0111161", .tipo = DIARIO_FILME, .origem = DIARIO_ORIG_PLAYER,
    .quando = 1704164645, .nota10 = 9, .tmdb = 278, .seg = 7200, .hora = 30,
    .flags = DIARIO_F_REVER | 0x8000, .tags = 3, .comPerfis = 2,
    .cor = 0x102030, .durSeg = 7800
  };
  DiarioEntrada diario[] = {
    filme,
    {.id = "tt0903747", .tipo = DIARIO_SERIE, .origem = DIARIO_ORIG_CONTA,
     .temporada = 0, .episodio = 3, .quando = 1704164645},
    {.id = "tmdb:123", .tipo = DIARIO_SERIE, .origem = DIARIO_ORIG_MANUAL},
    {.id = "kitsu:456", .tipo = DIARIO_SERIE, .temporada = 2, .episodio = 1,
     .quando = 1704164645},
    {.id = "local:ç\"\\\r\n\t\001", .tipo = DIARIO_FILME, .quando = 1704164645},
    {.id = "tt234", .tipo = DIARIO_FILME, .flags = DIARIO_F_PARCIAL, .dormiuSeg = 42},
    filme,
    {.id = "simkl:321", .tipo = DIARIO_SERIE, .temporada = 2, .quando = 1704164645},
    {.id = "tmdb:345", .tipo = DIARIO_FILME, .quando = LLONG_MAX},
  };
  diario[6].quando += 86400;
  DiarioLinhaExportacao csv[] = {
    {filme, "Coração, \"filme\"\r\nnovo", 1994, "Texto, \"olá\"\nlinha\rfinal"},
    {filme, "=fórmula", 2020, "=review"},
    {filme, "+fórmula", 2020, "+review"},
    {filme, "-123", 2020, "-123"},
    {filme, "@fórmula", 2020, "@review"},
    {filme, "\tfórmula", 2020, "\treview"},
    {filme, "\rfórmula", 2020, "\rreview"},
    {filme, "  =fórmula", 2020, "\n=review"},
    {diario[1], "série", 0, NULL},
    {diario[5], "parcial", 0, NULL},
    {filme, NULL, 0, NULL},
    {diario[8], "\177=controle", -1, "\"texto\""}
  };
  assert(diario_exportar_csv("amostra.csv", csv, sizeof csv / sizeof *csv));
  assert(diario_exportar_json("amostra.json", diario, sizeof diario / sizeof *diario));
}

static void exportarGrandes(void) {
  DiarioEntrada *diario = calloc(DIARIO_MAX, sizeof *diario);
  DiarioLinhaExportacao *csv = calloc(DIARIO_MAX, sizeof *csv);
  char longo[8193];
  assert(diario && csv);
  memset(longo, '"', sizeof longo - 1);
  longo[sizeof longo - 1] = 0;
  for (size_t i = 0; i < DIARIO_MAX; i++) {
    snprintf(diario[i].id, sizeof diario[i].id, "tt%07zu", i + 1);
    diario[i].tipo = DIARIO_FILME;
    diario[i].quando = 1704164645;
    csv[i].entrada = diario[i];
  }
  csv[DIARIO_MAX - 1].titulo = longo;
  csv[DIARIO_MAX - 1].review = longo;
  assert(diario_exportar_csv("grande.csv", csv, DIARIO_MAX));
  assert(diario_exportar_json("grande.json", diario, DIARIO_MAX));
  free(csv);
  free(diario);
}

static void inicializar(const char *caminho) {
  FILE *f = fopen(caminho, "wb");
  assert(f && fputs("anterior", f) >= 0 && fclose(f) == 0);
}

static void substituirAtomico(void) {
  struct stat st;
  inicializar("substituido.csv");
  inicializar("substituido.json");
  FILE *csv = fopen("substituido.csv", "rb");
  FILE *json = fopen("substituido.json", "rb");
  assert(csv && json);
  assert(chmod("substituido.csv", 0644) == 0 && chmod("substituido.json", 0644) == 0);
  mode_t anterior = umask(0777);
  assert(diario_exportar_csv("./substituido.csv", NULL, 0));
  assert(diario_exportar_json("./substituido.json", NULL, 0));
  umask(anterior);
  assert(fgetc(csv) == 'a' && fgetc(json) == 'a');
  assert(fclose(csv) == 0 && fclose(json) == 0);
  assert(stat("substituido.csv", &st) == 0 && (st.st_mode & 0777) == 0600);
  assert(stat("substituido.json", &st) == 0 && (st.st_mode & 0777) == 0600);
}

static void limparAoFalhar(void) {
  struct rlimit anterior, limite;
  assert(mkdir("diretorio", 0700) == 0);
  assert(!diario_exportar_csv("diretorio", NULL, 0));
  assert(!diario_exportar_json("diretorio", NULL, 0));
  assert(!diario_exportar_csv("ausente/saida.csv", NULL, 0));
  assert(!diario_exportar_json("ausente/saida.json", NULL, 0));

  inicializar("falha.csv");
  inicializar("falha.json");
  assert(getrlimit(RLIMIT_FSIZE, &anterior) == 0);
  limite = anterior;
  limite.rlim_cur = 1;
  void (*tratador)(int) = signal(SIGXFSZ, SIG_IGN);
  assert(tratador != SIG_ERR && setrlimit(RLIMIT_FSIZE, &limite) == 0);
  assert(!diario_exportar_csv("falha.csv", NULL, 0));
  assert(!diario_exportar_json("falha.json", NULL, 0));
  assert(setrlimit(RLIMIT_FSIZE, &anterior) == 0);
  assert(signal(SIGXFSZ, tratador) != SIG_ERR);
}

int main(void) {
  exportarVazios();
  exportarAmostra();
  exportarGrandes();
  substituirAtomico();
  limparAoFalhar();
  return 0;
}
