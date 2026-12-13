// Deterministic regression test for 100% (1.0f) factory UI/text scale on 2.1:
// 1. Fresh install -> ajustes_escala_texto()==1.0f, ajustes_tamanho_ui()==1.0f,
//    ajustes_tamanho_ajustes()==1.0f, gfx_escala_ui()==1.0f.
// 2. Legacy 100% profile is never downgraded to 85%; v1 85% default migrates
//    once to 100% while preserving non-default scales (90/110/120/130%).
// 3. Large TVs (>= 75", via inches or TV model) stay at 100% with zero double
//    reduction (never 0.85 * 0.85 = 0.7225f).
// 4. Explicit manual choices (including 85%, 120%, etc.) and NUVIO_TAMANHO_UI
//    are respected and persisted.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

static void write_file(const char *dir, const char *content) {
  char p[1200];
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  FILE *f = fopen(p, "w");
  assert(f);
  fputs(content, f);
  fclose(f);
}

static char *read_file(const char *dir) {
  char p[1200];
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  FILE *f = fopen(p, "r");
  assert(f);
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  assert(n >= 0);
  rewind(f);
  char *buf = malloc((size_t)n + 1);
  assert(buf);
  size_t got = fread(buf, 1, (size_t)n, f);
  buf[got] = 0;
  fclose(f);
  return buf;
}

static int nearf(float a, float b) { return fabsf(a - b) < 1e-5f; }

int main(int argc, char **argv) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-escala100-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);

  // Subprocess mode for physical-panel cache isolation (tamanhoUiAutomatico caches once per process).
  if (argc == 4 && !strcmp(argv[1], "--panel")) {
    assert(setenv("NUVIO_PANEL_INCHES", argv[2], 1) == 0);
    unsetenv("NUVIO_TV_MODEL");
    float wantUi = (float)atof(argv[3]);
    ajustes_dir(dir);
    assert(nearf(ajustes_tamanho_ui(), wantUi));
    assert(nearf(ajustes_escala_texto(), 1.0f));
    assert(nearf(gfx_escala_ui_base(), wantUi));
    assert(nearf(gfx_escala_txt(), 1.0f));
    assert(nearf(gfx_escala_ui(), wantUi));
    if (wantUi == 1.0f) {
      assert(nearf(ajustes_tamanho_ajustes(), 1.0f));
      // Even when user manually chooses 85% text scale on a >=75" TV, no 0.7225 double reduction.
      assert(definirValorDireto(AJ_ESCALA_TEXTO, 0));
      assert(nearf(ajustes_escala_texto(), 0.85f));
      assert(nearf(gfx_escala_ui(), 0.85f));
      assert(gfx_escala_ui() >= 0.85f - 1e-5f);
    }
    return 0;
  }

  if (argc == 4 && !strcmp(argv[1], "--model")) {
    unsetenv("NUVIO_PANEL_INCHES");
    assert(setenv("NUVIO_TV_MODEL", argv[2], 1) == 0);
    float wantUi = (float)atof(argv[3]);
    ajustes_dir(dir);
    assert(nearf(ajustes_tamanho_ui(), wantUi));
    assert(nearf(ajustes_escala_texto(), 1.0f));
    assert(nearf(gfx_escala_ui(), wantUi));
    assert(nearf(ajustes_tamanho_ajustes(), 1.0f));
    return 0;
  }

  // 1. Fresh installation (no ajustes.txt)
  unsetenv("NUVIO_PANEL_INCHES");
  unsetenv("NUVIO_TV_MODEL");
  assert(ESCALA_TEXTO_PADRAO == 2);
  assert(valorPadrao[AJ_ESCALA_TEXTO] == 2);
  assert(valorPadrao[AJ_TAMANHO_UI] == UI_SIZE_AUTO);
  assert(valorPadrao[AJ_TAMANHO_AJUSTES] == 2);
  ajustes_dir(dir);
  assert(nearf(ajustes_escala_texto(), 1.0f));
  assert(nearf(ajustes_tamanho_ui(), 1.0f));
  assert(nearf(ajustes_tamanho_ajustes(), 1.0f));
  assert(nearf(gfx_escala_ui_base(), 1.0f));
  assert(nearf(gfx_escala_txt(), 1.0f));
  assert(nearf(gfx_escala_ui(), 1.0f));

  // 2. Physical panel heuristic: common & large TVs (>=75") stay 1.0f; <=43" keeps 1.15f.
  {
    const float panels[] = { 0, NAN, -5, 19, 32, 43, 44, 50, 55, 65, 74, 75, 77, 83, 85, 98, 100, 121 };
    const float expect[] = { 1, 1, 1, 1, 1.15f, 1.15f, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    for (size_t i = 0; i < sizeof panels / sizeof *panels; i++)
      assert(nearf(ui_size_inches(panels[i]), expect[i]));
  }

  // 3. Legacy profile with 100% saved is NEVER downgraded to 85%.
  write_file(dir, "escalaTextoLocal 2\n");
  ajustes_dir(dir);
  assert(nearf(ajustes_escala_texto(), 1.0f));
  assert(nearf(gfx_escala_ui(), 1.0f));
  {
    char *saved = read_file(dir);
    assert(strstr(saved, "escalaTextoLocal 2\n") != NULL);
    assert(strstr(saved, "escalaTextoVersaoLocal 2\n") != NULL);
    free(saved);
  }
  ajustes_dir(dir);
  assert(nearf(ajustes_escala_texto(), 1.0f));

  // 4. v1 profile downgraded automatically to 85% (and unversioned 85%) restores to 100% once.
  write_file(dir, "escalaTextoLocal 0\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(dir);
  assert(nearf(ajustes_escala_texto(), 1.0f));
  assert(nearf(gfx_escala_ui(), 1.0f));
  {
    char *saved = read_file(dir);
    assert(strstr(saved, "escalaTextoLocal 2\n") != NULL);
    assert(strstr(saved, "escalaTextoVersaoLocal 2\n") != NULL);
    free(saved);
  }
  write_file(dir, "escalaTextoLocal 0\n");
  ajustes_dir(dir);
  assert(nearf(ajustes_escala_texto(), 1.0f));

  // 5. Non-default legacy/v1 scales (90/110/120/130%) are preserved on migration.
  {
    const int idx[] = { 1, 3, 4, 5 };
    const float sc[] = { 0.9f, 1.1f, 1.2f, 1.3f };
    for (size_t i = 0; i < 4; i++) {
      char buf[128];
      snprintf(buf, sizeof buf, "escalaTextoLocal %d\nescalaTextoVersaoLocal 1\n", idx[i]);
      write_file(dir, buf);
      ajustes_dir(dir);
      assert(valor[AJ_ESCALA_TEXTO] == idx[i]);
      assert(nearf(ajustes_escala_texto(), sc[i]));
    }
  }

  // 6. Explicit manual choices (including 85% and 120%) survive persistence & reload.
  {
    const float txtScales[6] = { 0.85f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f };
    for (int i = 0; i < 6; i++) {
      assert(definirValorDireto(AJ_ESCALA_TEXTO, i));
      assert(gravar());
      ajustes_dir(dir);
      assert(valor[AJ_ESCALA_TEXTO] == i);
      assert(nearf(ajustes_escala_texto(), txtScales[i]));
      assert(nearf(gfx_escala_txt(), txtScales[i]));
    }
    assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
    assert(gravar());

    const float uiScales[8] = { 1.0f, 1.2f, 1.3f, 1.5f, 0.8f, 0.85f, 0.9f, 1.15f };
    for (int i = 0; i < 8; i++) {
      assert(definirValorDireto(AJ_TAMANHO_UI, i));
      assert(gravar());
      ajustes_dir(dir);
      assert(valor[AJ_TAMANHO_UI] == i);
      assert(nearf(ajustes_tamanho_ui(), uiScales[i]));
      assert(nearf(gfx_escala_ui(), uiScales[i]));
    }
    assert(definirValorDireto(AJ_TAMANHO_UI, UI_SIZE_AUTO));
    assert(gravar());
    ajustes_dir(dir);
    assert(nearf(ajustes_tamanho_ui(), 1.0f));
    assert(nearf(gfx_escala_ui(), 1.0f));
  }

  printf("ajustes_escala_padrao_100: PASS\n");
  return 0;
}
