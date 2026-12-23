// Monta as paginas do celular do Guia em cada idioma e grava em <dir>/<nome>-<n>.html.
// O texto entra no script entre aspas simples: um apostrofo da traducao derrubava o
// script inteiro (dinamarques e turco). Quem confere e o node, em paginas_celular_js.sh.
#include "edremoto.h"
#include "idioma.h"
#include "idiomacod.h"
#include "paginajs.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int lg;
int ajustes_idioma(void) { return lg; }
int ajustes_idioma_ingles(void) { return lg == IDIOMA_EN; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 0.5f; }

static const char *dir;
int celular_abrir_sessao(const char *titulo, const char *html) {
  char cam[1200];
  FILE *f;
  snprintf(cam, sizeof cam, "%s/%s-%02d.html", dir, titulo[0] == 'E' ? "editor" : "fonte", lg);
  f = fopen(cam, "wb");
  if (!f) { perror(cam); exit(1); }
  fputs(html, f);
  fclose(f);
  return 1;
}
void celular_fechar(void) {}
void celular_sessao_opcoes(int s, int n) { (void)s; (void)n; }

int edremoto_codigo_atual(char *c, size_t n, time_t *e, int *u) { (void)e; *u = 0; snprintf(c, n, "ABC123"); return 1; }
int edremoto_gerar_codigo(char *c, size_t n, time_t *e) { (void)e; snprintf(c, n, "ABC123"); return 1; }
int edremoto_obter_edicao(const char *id, EdremotoCanalEdicao *o) { (void)id; (void)o; return 0; }
int edremoto_obter_pendencia(const char *id, EdremotoCanalEdicao *o) { (void)id; (void)o; return 0; }
static int guia_canal_regra_campos(int i, const char **a, const char **b, const char **c, const char **d, const char **e) {
  (void)a; (void)b; (void)c; (void)d; (void)e;
  return i < 1;
}
static int guia_canal_campos(int i, const char **id, const char **nome, const char **c, const char **d, const char **e) {
  (void)c; (void)d; (void)e; (void)i;
  *id = "c1"; *nome = "Canal d'Aqui \"HD\" </script>";
  return 1;
}
static unsigned gv_edremoto_reset_seq;
static int phone_stage;
static char message[200];
static atomic_int phone_counts[3], phone_parts;
static void go(const char *t) { (void)t; }
#include "paginas.inc"

int main(int argc, char **argv) {
  char b[8];
  dir = argc > 1 ? argv[1] : ".";
  // O corte nunca deixa meia escapada no fim.
  if (strcmp(pagina_js(b, sizeof b, "''''"), "\\'")) { printf("FALHOU: corte \"%s\"\n", b); return 1; }
  for (lg = 0; lg < IDIOMA_N; lg++) { phone(); gv_edremoto_sessao(0); }
  return 0;
}
