// Deterministic regression test for 100% (1.0f) factory UI/text scale on 2.1:
// 1. Fresh install -> ajustes_escala_texto()==1.0f, ajustes_tamanho_ui()==1.0f,
//    ajustes_tamanho_ajustes()==1.0f, gfx_escala_ui()==1.0f.
// 2. Legacy 100% profile is never downgraded to 85%; v1 85% default migrates
//    once to 100% while preserving non-default scales (90/110/120/130%).
// 3. Large TVs (>= 75", via inches or TV model) stay at 100% with zero double
//    reduction (never 0.85 * 0.85 = 0.7225f).
// 4. Explicit manual choices (including 85%, 120%, etc.) and NUVIO_TAMANHO_UI
//    are respected and persisted.
// 5. Real profile switch (sync_abrir_sessao) updates renderer + disk even when the
//    destination equals the defaults (also after two resets); saved presets keep
//    an explicit 85% across an older client's rewrite of the synced list.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <sys/wait.h>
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

static const float ESCALA_F[6] = { 0.85f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f };

static int escala_no_disco(void) {
  char *txt = dados_ler("ajustes.txt"), *p;
  int idx = -1;
  if (txt && (p = strstr(txt, CHAVE[AJ_ESCALA_TEXTO]))) sscanf(p + strlen(CHAVE[AJ_ESCALA_TEXTO]), "%d", &idx);
  free(txt);
  return idx;
}

static void relatar(const char *onde, int perfil, int want) {
  printf("[%s] perfil=%d want=%d valor=%d getter=%.2f gfx=%.2f disco=%d\n", onde, perfil, want,
         valor[AJ_ESCALA_TEXTO], ajustes_escala_texto(), gfx_escala_txt(), escala_no_disco());
  fflush(stdout);
}

static void assert_escala_efetiva(int want) {
  assert(valor[AJ_ESCALA_TEXTO] == want);
  assert(nearf(ajustes_escala_texto(), ESCALA_F[want]));
  assert(nearf(gfx_escala_txt(), ESCALA_F[want]));
  char linha[64], *txt = dados_ler("ajustes.txt");
  assert(txt);
  snprintf(linha, sizeof linha, "%s %d\n", CHAVE[AJ_ESCALA_TEXTO], want);
  assert(strstr(txt, linha));
  assert(strstr(txt, "escalaTextoVersaoLocal 2\n"));
  free(txt);
}

// A brand-new process (perfis_carregar_ativo + ajustes_dir) must reopen `want`.
static void reabrir_em_outro_processo(const char *argv0, const char *dir, int perfil, int want) {
  char sp[16], sw[16];
  snprintf(sp, sizeof sp, "%d", perfil);
  snprintf(sw, sizeof sw, "%d", want);
  fflush(NULL);
  pid_t pid = fork();
  assert(pid >= 0);
  if (pid == 0) {
    execl(argv0, argv0, "--reabrir", dir, sp, sw, (char *)NULL);
    _exit(127);
  }
  int st = 0;
  assert(waitpid(pid, &st, 0) == pid);
  assert(WIFEXITED(st) && WEXITSTATUS(st) == 0);
}

// Profile 2 copy as the factory writer stores it: every profile key, scale `esc`,
// version line removed (versao < 0) or rewritten to `versao`.
static void perfil2_fabrica(int esc, int versao) {
  int vv[AJ_N];
  memcpy(vv, valorPadrao, sizeof vv);
  vv[AJ_ESCALA_TEXTO] = esc;
  assert(perfilGravarVetor(2, vv));
  char *t = dados_ler("ajustes-p2.txt"), *m;
  assert(t && (m = strstr(t, "escalaTextoVersaoLocal 2\n")));
  size_t cab = (size_t)(m - t), n = strlen(t) + 64;
  char *out = malloc(n);
  assert(out);
  memcpy(out, t, cab);
  out[cab] = 0;
  if (versao >= 0) snprintf(out + cab, n - cab, "escalaTextoVersaoLocal %d\n", versao);
  strcat(out, m + strlen("escalaTextoVersaoLocal 2\n"));
  assert(dados_gravar("ajustes-p2.txt", out));
  free(out);
  free(t);
}

// P1-A through the real switch (perfis_definir_ativo + sync_abrir_sessao): the
// two profiles differ only in the scale, so the destination lands on the
// defaults that sync_trocar_perfil installs before restoring.
static void test_troca_sessao(const char *argv0, const char *dir, int caso) {
  static const struct { int p1, p2esc, p2versao, want; } C[] = {
    { 3, 0, -1, 2 },   // 110% -> factory profile 2 from the old default, unversioned
    { 3, 0,  1, 2 },   // 110% -> factory profile 2, v1
    { 0, 0, -9, 2 },   // explicit 85% -> partial legacy file with only escalaTextoLocal 0
    { 0, 2,  2, 2 },   // explicit 85% -> v2 100% (and back)
    { 3, 0,  2, 0 },   // 110% -> explicit v2 85% is kept
    { 2, 3, -1, 3 },   // 100% -> legacy manual 110% is kept
    { 3, -1, 0, 2 },   // 110% -> profile 2 without a copy: factory 100%
  };
  assert(caso >= 0 && caso < (int)(sizeof C / sizeof *C));
  unsetenv("NUVIO_PANEL_INCHES");
  unsetenv("NUVIO_TV_MODEL");
  assert(dados_gravar("ajustes-escopo.txt", "2\n"));
  ajustes_dir(dir);
  if (C[caso].p2esc < 0) dados_apagar("ajustes-p2.txt");
  else if (C[caso].p2versao == -9) assert(dados_gravar("ajustes-p2.txt", "escalaTextoLocal 0\n"));
  else perfil2_fabrica(C[caso].p2esc, C[caso].p2versao);

  perfis_definir_ativo(1);
  assert(definirValorDireto(AJ_ESCALA_TEXTO, C[caso].p1));
  assert(gravar());
  assert(nearf(gfx_escala_txt(), ESCALA_F[C[caso].p1]));

  perfis_definir_ativo(2);
  sync_abrir_sessao(1);
  assert(perfis_ativo() == 2);
  relatar("troca", 2, C[caso].want);
  reabrir_em_outro_processo(argv0, dir, 2, C[caso].want);
  assert_escala_efetiva(C[caso].want);

  perfis_definir_ativo(1);
  sync_abrir_sessao(2);
  assert(perfis_ativo() == 1);
  relatar("volta", 1, C[caso].p1);
  reabrir_em_outro_processo(argv0, dir, 1, C[caso].p1);
  assert_escala_efetiva(C[caso].p1);
}

// Saved presets are explicit snapshots: 85% without a marker is kept; only an
// explicit v1 marker is the old default. The writer marks v2.
static void test_presets_escala(void) {
  char file[80], buf[512];
  const char *k = CHAVE[AJ_ESCALA_TEXTO];
  assert(ajPenPresetStored(AJ_ESCALA_TEXTO));
  snprintf(file, sizeof file, "settings-presets-%d.txt", perfis_ativo());
  snprintf(buf, sizeof buf,
           "name=Base\n%s=0\nname=V1\nescalaTextoVersaoLocal=1\n%s=0\nname=Manual\n%s=3\n"
           "name=Novo85\nescalaTextoVersaoLocal=2\n%s=0\nname=Sem\n",
           k, k, k, k);
  assert(dados_gravar(file, buf));
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
  ajPenSavedForget();
  ajPenSavedLoad();
  assert(ajPenSavedCount == 5);
  assert(ajPenSavedValues[0][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedValues[1][AJ_ESCALA_TEXTO] == 2);
  assert(ajPenSavedValues[2][AJ_ESCALA_TEXTO] == 3);
  assert(ajPenSavedValues[3][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedValues[4][AJ_ESCALA_TEXTO] == -1);
  {
    int achou = 0;
    ajPenSavedPrepare(0);
    for (int i = 0; i < rvN; i++) if (rvOps[i] == AJ_ESCALA_TEXTO) achou = rvDepois[i] == 0;
    assert(achou);
  }
  ajPenSavedPrepare(1);
  for (int i = 0; i < rvN; i++) assert(rvOps[i] != AJ_ESCALA_TEXTO);

  assert(definirValorDireto(AJ_ESCALA_TEXTO, 0));
  assert(ajPenSavedSave("Agora85"));
  char *t = dados_ler(file);
  assert(t && strstr(t, "name=Agora85\nescalaTextoVersaoLocal=2\n"));
  free(t);
  ajPenSavedForget();
  ajPenSavedLoad();
  assert(ajPenSavedCount == 6);
  assert(ajPenSavedValues[0][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedValues[1][AJ_ESCALA_TEXTO] == 2);
  assert(ajPenSavedValues[2][AJ_ESCALA_TEXTO] == 3);
  assert(ajPenSavedValues[3][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedValues[4][AJ_ESCALA_TEXTO] == -1);
  assert(ajPenSavedValues[5][AJ_ESCALA_TEXTO] == 0);
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
  assert(gravar());
  ajPenSavedForget();
}

// The preset writer of cb5a6136 (before the marker): only known keys survive.
static void presets_escritor_legado(const char *file) {
  char *data = malloc(AJ_PEN_SAVED * AJ_N * 128);
  size_t pos = 0, cap = AJ_PEN_SAVED * AJ_N * 128;
  assert(data);
  data[0] = 0;
  for (int slot = 0; slot < ajPenSavedCount; slot++) {
    pos += snprintf(data + pos, cap - pos, "name=%s\n", ajPenSavedNames[slot]);
    for (int op = 0; op < AJ_N; op++) if (ajPenSavedValues[slot][op] >= 0) {
      int value = ajPenSavedValues[slot][op];
      if (op == AJ_LEG1_OPACIDADE) value = leg_opacidade_do_indice(value);
      pos += snprintf(data + pos, cap - pos, "%s=%d\n", CHAVE[op], value);
    }
  }
  assert(dados_gravar(file, data));
  free(data);
}

// discussion_r4905923725: a v2 client saves an explicit 85% preset, an older
// client deletes another preset of the synced list (dropping every marker), and
// the v2 client saves a new preset without applying the first one.
static void test_presets_ida_volta(void) {
  char file[80], linha[96];
  snprintf(file, sizeof file, "settings-presets-%d.txt", perfis_ativo());
  dados_apagar(file);
  ajPenSavedForget();
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 0));
  assert(ajPenSavedSave("Explicit85"));
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 3));
  assert(ajPenSavedSave("DeleteMe"));
  char *t = dados_ler(file);
  assert(t && strstr(t, "name=Explicit85\nescalaTextoVersaoLocal=2\n"));
  free(t);

  ajPenSavedForget();
  ajPenSavedLoad();
  assert(ajPenSavedCount == 2 && !strcmp(ajPenSavedNames[1], "DeleteMe"));
  ajPenSavedCount = 1;
  presets_escritor_legado(file);
  t = dados_ler(file);
  assert(t && !strstr(t, "escalaTextoVersaoLocal") && !strstr(t, "DeleteMe"));
  snprintf(linha, sizeof linha, "%s=0\n", CHAVE[AJ_ESCALA_TEXTO]);
  assert(strstr(t, linha));
  free(t);

  assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
  ajPenSavedForget();
  ajPenSavedLoad();
  printf("[presets] apos escritor legado: Explicit85=%d\n", ajPenSavedValues[0][AJ_ESCALA_TEXTO]);
  assert(ajPenSavedCount == 1 && ajPenSavedValues[0][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedSave("Different"));
  ajPenSavedForget();
  ajPenSavedLoad();
  printf("[presets] apos salvar Different: Explicit85=%d Different=%d\n",
         ajPenSavedValues[0][AJ_ESCALA_TEXTO], ajPenSavedValues[1][AJ_ESCALA_TEXTO]);
  fflush(stdout);
  assert(ajPenSavedCount == 2);
  assert(ajPenSavedValues[0][AJ_ESCALA_TEXTO] == 0);
  assert(ajPenSavedValues[1][AJ_ESCALA_TEXTO] == 2);
  t = dados_ler(file);
  assert(t && strstr(t, "name=Explicit85\nescalaTextoVersaoLocal=2\n"));
  free(t);
  {
    int achou = 0;
    ajPenSavedPrepare(0);
    for (int i = 0; i < rvN; i++)
      if (rvOps[i] == AJ_ESCALA_TEXTO) achou = rvAntes[i] == 2 && rvDepois[i] == 0;
    assert(achou);
  }
  assert(valor[AJ_ESCALA_TEXTO] == 2);
  dados_apagar(file);
  ajPenSavedForget();
}

// Two resets before one restore keep the first capture; an aborted restore and
// a reload drop it.
static void test_padrao_duplo(const char *dir) {
  unsetenv("NUVIO_PANEL_INCHES");
  unsetenv("NUVIO_TV_MODEL");
  assert(dados_gravar("ajustes-escopo.txt", "2\n"));
  ajustes_dir(dir);
  dados_apagar("ajustes-p2.txt");
  perfis_definir_ativo(1);
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 3));
  assert(gravar());
  perfis_definir_ativo(2);
  ajustes_perfil_padrao();
  ajustes_perfil_padrao();
  ajustes_perfil_restaurar(2);
  relatar("duplo", 2, 2);
  assert_escala_efetiva(2);
  assert(!perfilAntesPadraoOk);
  ajustes_perfil_padrao();
  assert(ajustes_perfil_restaurar(0) == 0 && !perfilAntesPadraoOk);
  ajustes_perfil_padrao();
  ajustes_dir(dir);
  assert(!perfilAntesPadraoOk);
  ajustes_perfil_padrao();
  ajustes_perfil_esquecer();
  assert(!perfilAntesPadraoOk);
}

static void test_perfil_local_escala(const char *dir) {
  // 8. Profile local copy restore (P1-A: ajustes-p<N>.txt):
  //    (a) Local migration to 100% -> restoring old unversioned or v1 ajustes-p2.txt
  //        with factory 85% (0) must NOT revert to 85%, and reload from disk stays 100%.
  //    (b) Absent escalaTextoLocal in ajustes-p2.txt stays absent (does not clobber).
  //    (c) Old unversioned ajustes-p2.txt with pre-v2 manual choice (110% = 3) preserves 110%.
  //    (d) Round-trip v2 profile switch: profile 2 with explicit 85% (saved via
  //        ajustes_perfil_guardar with escalaTextoVersaoLocal 2) <-> profile 1 (100%)
  //        preserves explicit 85% on switch back and on reload from disk.
  assert(dados_gravar("ajustes-escopo.txt", "2\n"));
  write_file(dir, "escalaTextoLocal 0\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(dir);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));
  ajustes_perfil_guardar(1);

  // (a1) Legacy unversioned ajustes-p2.txt carrying factory 85% (0) + another changed key.
  assert(dados_gravar("ajustes-p2.txt", "escalaTextoLocal 0\nvidroOpacLocal 1\n"));
  assert(ajustes_perfil_restaurar(2) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 2);
  assert(nearf(ajustes_escala_texto(), 1.0f));
  assert(nearf(gfx_escala_txt(), 1.0f));
  ajustes_dir(dir);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));

  // (a2) Explicit v1 ajustes-p2.txt carrying factory 85% (0).
  assert(dados_gravar("ajustes-p2.txt", "escalaTextoVersaoLocal 1\nescalaTextoLocal 0\nvidroOpacLocal 2\n"));
  assert(ajustes_perfil_restaurar(2) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));
  ajustes_dir(dir);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));

  // (b) Absent key in ajustes-p2.txt stays absent in perfilLerVetor().
  assert(dados_gravar("ajustes-p2.txt", "vidroOpacLocal 3\n"));
  {
    int pv[AJ_N]; char ptem[AJ_N];
    memcpy(pv, valor, sizeof pv);
    assert(perfilLerVetor(2, pv, ptem) == 1);
    assert(ptem[AJ_ESCALA_TEXTO] == 0);
  }

  // (c) Pre-v2 manual non-default scale (110% = 3) in unversioned ajustes-p2.txt survives.
  assert(dados_gravar("ajustes-p2.txt", "escalaTextoLocal 3\n"));
  assert(ajustes_perfil_restaurar(2) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 3 && nearf(ajustes_escala_texto(), 1.1f));
  assert(nearf(gfx_escala_txt(), 1.1f));
  ajustes_dir(dir);
  assert(valor[AJ_ESCALA_TEXTO] == 3 && nearf(ajustes_escala_texto(), 1.1f));

  // (d) Round-trip v2 explicit 85% on profile 2 <-> 100% on profile 1.
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 0));
  assert(gravar());
  ajustes_perfil_guardar(2);
  {
    char *p2 = dados_ler("ajustes-p2.txt");
    assert(p2 && strstr(p2, "escalaTextoVersaoLocal 2\n") && strstr(p2, "escalaTextoLocal 0\n"));
    free(p2);
  }
  assert(ajustes_perfil_restaurar(1) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));
  assert(ajustes_perfil_restaurar(2) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));
  assert(nearf(gfx_escala_txt(), 0.85f));
  ajustes_dir(dir);
  assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));

  // Restore clean 100% baseline.
  assert(ajustes_perfil_restaurar(1) == 1);
  assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));
}

int main(int argc, char **argv) {
  if (argc == 5 && !strcmp(argv[1], "--reabrir")) {
    int want = atoi(argv[4]);
    assert(want >= 0 && want < 6);
    assert(setenv("NUVIO_DADOS", argv[2], 1) == 0);
    dados_iniciar(argv[2]);
    perfis_carregar_ativo();
    assert(perfis_ativo() == atoi(argv[3]));
    ajustes_dir(argv[2]);
    relatar("reabrir", perfis_ativo(), want);
    assert(valor[AJ_ESCALA_TEXTO] == want);
    assert(nearf(ajustes_escala_texto(), ESCALA_F[want]));
    assert(nearf(gfx_escala_txt(), ESCALA_F[want]));
    return 0;
  }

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

  if (argc == 2 && !strcmp(argv[1], "--p1a")) {
    test_perfil_local_escala(dir);
    return 0;
  }

  if (argc == 3 && !strcmp(argv[1], "--troca")) {
    test_troca_sessao(argv[0], dir, atoi(argv[2]));
    printf("ajustes_escala_padrao_100 --troca %s: PASS\n", argv[2]);
    return 0;
  }

  if (argc == 2 && !strcmp(argv[1], "--presets-rt")) {
    unsetenv("NUVIO_PANEL_INCHES");
    unsetenv("NUVIO_TV_MODEL");
    ajustes_dir(dir);
    test_presets_ida_volta();
    printf("ajustes_escala_padrao_100 --presets-rt: PASS\n");
    return 0;
  }

  if (argc == 2 && !strcmp(argv[1], "--padrao-duplo")) {
    test_padrao_duplo(dir);
    printf("ajustes_escala_padrao_100 --padrao-duplo: PASS\n");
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

  // 7. Cloud device backup restore (discussion_r4905440899):
  //    (a) Local migration to 100% -> applying old unversioned or v1 device backup
  //        with factory 85% (0) must NOT revert to 85%, and reload from disk must stay 100%.
  //    (b) Versioned v2+ device snapshot with explicit 85% must apply 85% and survive reload.
  //    (c) Old unversioned device backup with pre-v2 manual choice (e.g., 110% = 3) must apply
  //        and survive reload.
  //    (d) Round-trip via ajustesDeviceSnapshot() emits c_escalaTextoVersaoLocal >= 2 so
  //        explicit 85% saved in v2+ survives backup/restore.
  {
    assert(setenv("NUVIO_DEVICE_ID", "tv-escala-100-dev", 1) == 0);
    const char *devId = dados_aparelho_id();
    assert(devId && *devId);

    // (a1) Start from v1 85% on disk -> local migration brings it to 100% (v2).
    write_file(dir, "escalaTextoLocal 0\nescalaTextoVersaoLocal 1\n");
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));

    // Apply legacy unversioned device backup for this same device with c_escalaTextoLocal=0
    // (plus another changed local option so gravar() is exercised!).
    char blob[512];
    snprintf(blob, sizeof blob,
             "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_escalaTextoLocal\":0,\"c_vidroOpacLocal\":1}}}}",
             devId);
    ajustes_aplicar_blob(blob);
    assert(valor[AJ_ESCALA_TEXTO] == 2);
    assert(nearf(ajustes_escala_texto(), 1.0f));
    assert(nearf(gfx_escala_txt(), 1.0f));
    assert(nearf(gfx_escala_ui(), 1.0f));
    // Reload from disk: must STILL be 100% (not poisoned to 85% with v2 marker!).
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 2);
    assert(nearf(ajustes_escala_texto(), 1.0f));
    assert(nearf(gfx_escala_txt(), 1.0f));

    // (a2) Same check with explicit v1 versioned backup carrying factory 85% (0).
    snprintf(blob, sizeof blob,
             "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_escalaTextoLocal\":0,\"c_escalaTextoVersaoLocal\":1,\"c_vidroOpacLocal\":2}}}}",
             devId);
    ajustes_aplicar_blob(blob);
    assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 2 && nearf(ajustes_escala_texto(), 1.0f));

    // (b) Versioned v2 device backup with explicit manual 85% (0) MUST apply and persist 85%.
    snprintf(blob, sizeof blob,
             "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_escalaTextoLocal\":0,\"c_escalaTextoVersaoLocal\":2}}}}",
             devId);
    ajustes_aplicar_blob(blob);
    assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));
    assert(nearf(gfx_escala_txt(), 0.85f));
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));

    // (c) Old unversioned device backup with pre-v2 manual choice (110% = 3) MUST apply and persist 110%.
    snprintf(blob, sizeof blob,
             "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_escalaTextoLocal\":3}}}}",
             devId);
    ajustes_aplicar_blob(blob);
    assert(valor[AJ_ESCALA_TEXTO] == 3 && nearf(ajustes_escala_texto(), 1.1f));
    assert(nearf(gfx_escala_txt(), 1.1f));
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 3 && nearf(ajustes_escala_texto(), 1.1f));

    // (d) Round-trip snapshot: user chooses explicit 85%, exports via ajustesDeviceSnapshot(),
    //     resets local state to 100%, restores snapshot -> gets explicit 85% back.
    assert(definirValorDireto(AJ_ESCALA_TEXTO, 0));
    assert(gravar());
    char *snap = ajustesDeviceSnapshot();
    assert(snap && strstr(snap, "\"c_escalaTextoVersaoLocal\":2"));
    char *wrapped = malloc(strlen(snap) + strlen(devId) + 64);
    assert(wrapped);
    snprintf(wrapped, strlen(snap) + strlen(devId) + 64,
             "{\"c_devices_v1\":{\"%s\":%s}}", devId, snap);
    assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
    assert(gravar());
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 2);
    ajustes_aplicar_blob(wrapped);
    assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == 0 && nearf(ajustes_escala_texto(), 0.85f));
    free(wrapped);
    free(snap);

    // Restore clean 100% baseline.
    assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
    assert(gravar());
  }

  test_perfil_local_escala(dir);
  test_presets_escala();
  test_presets_ida_volta();

  printf("ajustes_escala_padrao_100: PASS\n");
  return 0;
}
