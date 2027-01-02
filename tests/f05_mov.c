/* Validacao independente dos contratos de movimento do Fluxo 05 (src/f05_mov.h).
 * Executa as 45 verificacoes canonicas (30 Live T0-T10 + 15 VOD VM1-VM16),
 * confere amostras das curvas e, quando informados os CSVs de referencia
 * (curvas.csv e vod/curvas.csv), valida 100% das linhas contra o oraculo. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "f05_mov.h"

static int live_checks = 0;
static int vod_checks = 0;
static int helper_checks = 0;

#define CHECK_LIVE(expr) do { \
  ++live_checks; \
  if (!(expr)) { \
    fprintf(stderr, "FALHA live linha %d: %s\n", __LINE__, #expr); \
    return EXIT_FAILURE; \
  } \
} while (0)

#define CHECK_VOD(expr, label) do { \
  ++vod_checks; \
  if (!(expr)) { \
    fprintf(stderr, "FALHA vod (%s) linha %d: %s\n", (label), __LINE__, #expr); \
    return EXIT_FAILURE; \
  } \
} while (0)

#define CHECK_HELPER(expr, label) do { \
  ++helper_checks; \
  if (!(expr)) { \
    fprintf(stderr, "FALHA helper (%s) linha %d: %s\n", (label), __LINE__, #expr); \
    return EXIT_FAILURE; \
  } \
} while (0)

static int verificar_curva_live_csv(const char *path, int *out_rows) {
  FILE *fp = fopen(path, "r");
  char linha[512];
  char esperada[512];
  int t;
  int rows = 0;
  if (!fp) {
    fprintf(stderr, "Nao foi possivel abrir CSV live: %s\n", path);
    return 0;
  }
  if (!fgets(linha, (int)sizeof(linha), fp)) {
    fclose(fp);
    fprintf(stderr, "CSV live vazio: %s\n", path);
    return 0;
  }
  linha[strcspn(linha, "\r\n")] = '\0';
  if (strcmp(linha, "ms,B500,T4_topo,hero_alpha,T1_x,T1_w,detalhe_alpha,"
                    "T6_liga_x,folha_alpha,veu_alpha,T8_wA,"
                    "fechar_fracao_restante,T10_barra,T10_seg") != 0) {
    fclose(fp);
    fprintf(stderr, "Cabecalho inesperado em CSV live: %s\n", linha);
    return 0;
  }
  for (t = 0; t <= 6000; t++) {
    double b, e;
    if (!(t <= 500 || t % 100 == 0 || t == 5999)) continue;
    if (!fgets(linha, (int)sizeof(linha), fp)) {
      fclose(fp);
      fprintf(stderr, "EOF precoce em CSV live no t=%d\n", t);
      return 0;
    }
    linha[strcspn(linha, "\r\n")] = '\0';
    b = f05_B((double)t / F05_DUR_MORF_MS);
    e = f05_ilha_abrir((double)t);
    snprintf(esperada, sizeof(esperada),
             "%.3f,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d",
             (double)t,
             b,
             f05_t4_dock_y(b),
             f05_t4_heroi_alfa(b),
             720.0 + 192.0 * b,
             1152.0 - 192.0 * b,
             f05_t1_detalhe_alfa(b),
             f05_mix(1515.0, 48.0, e),
             f05_ilha_conteudo_alfa((double)t),
             f05_ilha_veu_alfa((double)t),
             f05_mix(900.0, 1200.0, f05_B((double)t / F05_DUR_MULTIVIEW_MS)),
             f05_ilha_fechar_restante((double)t, F05_DUR_ILHA_FECHAR_MS),
             f05_t10_barra((double)t),
             f05_t10_segundos(t));
    if (strcmp(linha, esperada) != 0) {
      fclose(fp);
      fprintf(stderr, "Divergencia CSV live t=%d:\n  obtido:   %s\n  esperado: %s\n",
              t, esperada, linha);
      return 0;
    }
    ++rows;
  }
  if (fgets(linha, (int)sizeof(linha), fp) != NULL) {
    fclose(fp);
    fprintf(stderr, "Linhas extras no fim de CSV live\n");
    return 0;
  }
  fclose(fp);
  *out_rows = rows;
  return 1;
}

static int verificar_curva_vod_csv(const char *path, int *out_rows) {
  FILE *fp = fopen(path, "r");
  char linha[512];
  char esperada[512];
  int t;
  int rows = 0;
  if (!fp) {
    fprintf(stderr, "Nao foi possivel abrir CSV vod: %s\n", path);
    return 0;
  }
  if (!fgets(linha, (int)sizeof(linha), fp)) {
    fclose(fp);
    fprintf(stderr, "CSV vod vazio: %s\n", path);
    return 0;
  }
  linha[strcspn(linha, "\r\n")] = '\0';
  if (strcmp(linha, "ms,foco,scroll,arte_cache,lateral_x,palco_x,vm5_entrada,vm7_entrada") != 0) {
    fclose(fp);
    fprintf(stderr, "Cabecalho inesperado em CSV vod: %s\n", linha);
    return 0;
  }
  for (t = 0; t <= 1200; t += 10) {
    double s;
    if (!fgets(linha, (int)sizeof(linha), fp)) {
      fclose(fp);
      fprintf(stderr, "EOF precoce em CSV vod no t=%d\n", t);
      return 0;
    }
    linha[strcspn(linha, "\r\n")] = '\0';
    s = f05_vm4_lateral((double)t);
    snprintf(esperada, sizeof(esperada),
             "%d,%.6f,%.6f,%.6f,%.3f,%.3f,%.6f,%.6f",
             t,
             f05_vm1_foco((double)t),
             f05_vm2_scroll((double)t),
             f05_vm3_arte_cache((double)t),
             -312.0 + 360.0 * s,
             64.0 + 372.0 * s,
             f05_vm5_alfa((double)t),
             f05_vm7_alfa((double)t));
    if (strcmp(linha, esperada) != 0) {
      fclose(fp);
      fprintf(stderr, "Divergencia CSV vod t=%d:\n  obtido:   %s\n  esperado: %s\n",
              t, esperada, linha);
      return 0;
    }
    ++rows;
  }
  if (fgets(linha, (int)sizeof(linha), fp) != NULL) {
    fclose(fp);
    fprintf(stderr, "Linhas extras no fim de CSV vod\n");
    return 0;
  }
  fclose(fp);
  *out_rows = rows;
  return 1;
}

int main(int argc, char **argv) {
  const char *live_csv = NULL;
  const char *vod_csv = NULL;
  int i, hz;
  int live_rows = 0, vod_rows = 0;
  double x;

  for (i = 1; i + 1 < argc; i += 2) {
    if (strcmp(argv[i], "--live-csv") == 0) live_csv = argv[i + 1];
    else if (strcmp(argv[i], "--vod-csv") == 0) vod_csv = argv[i + 1];
  }

  /* ===== 30 verificacoes Live TV (ref/contrato.c) ===== */
  CHECK_LIVE(f05_t4_dock_y(f05_B(0.0 / 500.0)) == 451.0);
  CHECK_LIVE(f05_t4_dock_y(f05_B(500.0 / 500.0)) == 147.0);
  CHECK_LIVE(fabs(f05_t4_dock_y(f05_B(65.0 / 500.0)) - 299.0674) < 0.01);
  CHECK_LIVE(fabs(f05_mix(1515.0, 48.0, f05_ilha_abrir(44.0)) - 615.1964) < 0.01);
  CHECK_LIVE(f05_ilha_conteudo_alfa(40.0) == 0.0);
  CHECK_LIVE(f05_ilha_conteudo_alfa(120.0) == 0.5);
  CHECK_LIVE(f05_ilha_conteudo_alfa(200.0) == 1.0);
  CHECK_LIVE(!f05_t1_abas_ativas(1, 0.5));
  CHECK_LIVE(!f05_t1_abas_ativas(0, 1.0));
  CHECK_LIVE(f05_t1_abas_ativas(1, f05_B(0.131)));
  CHECK_LIVE(f05_t1_detalhe_alfa(f05_B(137.5 / 500.0)) > 0.999);
  CHECK_LIVE(f05_t1_detalhe_alfa(f05_B(0.0 / 500.0)) == 0.0);
  CHECK_LIVE(f05_t10_segundos(0) == 6);
  CHECK_LIVE(f05_t10_segundos(5999) == 1);
  CHECK_LIVE(f05_t10_segundos(6000) == 0);
  CHECK_LIVE(f05_t9_salto_30s(0, 29) == 0);
  CHECK_LIVE(f05_t9_salto_30s(0, 30) == 30);
  CHECK_LIVE(f05_t9_salto_30s(30, 59) == 30);
  CHECK_LIVE(f05_t9_salto_30s(45, 65) == 60);
  CHECK_LIVE(f05_t9_cursor(0.2, 50.0, 100.0) == 0.0);
  CHECK_LIVE(f05_t9_cursor(0.5, 0.0, 0.0) == -1.0);
  CHECK_LIVE(fabs(f05_t9_cursor(0.5, 10.0, 100.0) - 0.4) < 1e-6);
  x = f05_mix(48.0, 912.0, f05_B(0.275));
  CHECK_LIVE(f05_mix(x, 720.0, f05_B(0.0)) == x);
  CHECK_LIVE(f05_mix(x, 720.0, f05_B(1.0)) == 720.0);
  for (hz = 30; hz <= 120; hz *= 2) {
    double p = 0.0, dt = 2.0 / (double)hz;
    for (i = 0; i < hz / 2; i++) p = f05_sat(p + dt);
    CHECK_LIVE(fabs(p - 1.0) < 1e-9);
    for (i = 0; i < hz / 2; i++) p = f05_sat(p - dt);
    CHECK_LIVE(p < 1e-9);
  }

  /* ===== 15 verificacoes VOD (ref/vod/contrato.c) ===== */
  CHECK_VOD(fabs(f05_vm1_foco(120.0) - 0.950213) < 1e-6, "VM1 120");
  CHECK_VOD(fabs(539.0 + 173.0 * f05_vm1_foco(120.0) - 703.39) < 0.01, "aba x");
  CHECK_VOD(fabs(155.0 + 67.0 * f05_vm1_foco(120.0) - 218.66) < 0.01, "aba w");
  CHECK_VOD(fabs(f05_vm2_scroll(146.0) - 0.50) < 0.002, "VM2");
  CHECK_VOD(64 + 2 * 242 == 548 && 534 + (351 - 321) / 2 == 549, "V-01");
  CHECK_VOD(f05_vm4_lateral(0.0) == 0.0 && f05_vm4_lateral(280.0) == 1.0 &&
            f05_vm4_lateral(140.0) > 0.96, "VM4 curva");
  CHECK_VOD(64.0 + 372.0 * f05_vm4_lateral(280.0) == 436.0 &&
            -312.0 + 360.0 * f05_vm4_lateral(280.0) == 48.0, "VM4 destino");
  CHECK_VOD(f05_vm5_alfa(200.0) == 0.5 && f05_vm5_aceita_baixo(201.0) &&
            !f05_vm5_aceita_baixo(200.0), "VM5 estrito");
  CHECK_VOD(!f05_vm7_pronto(103.0) && f05_vm7_alfa(104.0) == 0.5 &&
            f05_vm7_pronto(104.0), "VM7 inclusivo");
  for (hz = 30; hz <= 120; hz *= 2) {
    int pending = 1, count = 0;
    for (i = 0; i <= hz; i++) {
      double ms = 1000.0 * (double)i / (double)hz;
      if (pending && f05_vm5_aceita_baixo(ms)) {
        CHECK_VOD(ms > 200.0 && ms <= 200.0 + 1000.0 / (double)hz + 1e-6,
                  "primeiro quadro elegivel");
        pending = 0;
        ++count;
      }
    }
    CHECK_VOD(count == 1, "DOWN unico");
  }

  /* ===== Conferencia de contagem exata 30 + 15 = 45 ===== */
  if (live_checks != 30 || vod_checks != 15) {
    fprintf(stderr, "Contagem inesperada: live=%d vod=%d (esperado 30+15)\n",
            live_checks, vod_checks);
    return EXIT_FAILURE;
  }

  /* ===== Amostras embutidas das curvas de referencia (independente de arquivos externos) ===== */
  CHECK_HELPER(fabs(f05_t4_heroi_alfa(f05_B(30.0 / 500.0)) - 1.0) < 1e-6, "T4 hero 30ms");
  CHECK_HELPER(fabs(f05_t4_heroi_alfa(f05_B(65.0 / 500.0)) - 0.1674) < 1e-4, "T4 hero 65ms");
  CHECK_HELPER(fabs(f05_t4_heroi_alfa(f05_B(74.0 / 500.0)) - 0.0) < 1e-6, "T4 hero 74ms");
  CHECK_HELPER(fabs(720.0 + 192.0 * f05_B(100.0 / 500.0) - 850.9041) < 1e-4, "T1_x 100ms");
  CHECK_HELPER(fabs(f05_mix(900.0, 1200.0, f05_B(60.0 / 320.0)) - 1096.5658) < 1e-4, "T8_wA 60ms");
  CHECK_HELPER(fabs(f05_ilha_fechar_restante(90.0, 180.0) - 0.6846) < 1e-4, "fechar 90ms");
  CHECK_HELPER(fabs(f05_ilha_fechar_restante(180.0, 180.0) - 0.0) < 1e-6, "fechar 180ms");
  CHECK_HELPER(fabs(f05_vm3_arte_cache(400.0) - 0.5) < 1e-6, "VM3 400ms");
  CHECK_HELPER(fabs(f05_reduzido_alfa(60.0) - 0.5) < 1e-6, "reduzido 60ms");
  CHECK_HELPER(fabs(f05_reduzido_alfa(120.0) - 1.0) < 1e-6, "reduzido 120ms");

  /* ===== Helpers com estado: F05Rampa, F05Trecho (T0b-R sem salto), F05Ilha ===== */
  {
    F05Rampa r;
    f05_rampa_iniciar(&r, 0.0, 1, F05_DUR_MORF_MS);
    f05_rampa_avancar(&r, 65.0, 0);
    CHECK_HELPER(fabs(f05_t4_dock_y(f05_rampa_B(&r)) - 299.0674) < 0.01, "rampa 65ms");
    f05_rampa_alvo(&r, 0);
    CHECK_HELPER(fabs(r.p - 65.0 / 500.0) < 1e-9, "rampa reversao continua");
    f05_rampa_avancar(&r, 65.0, 0);
    CHECK_HELPER(fabs(r.p) < 1e-9 && !f05_rampa_em_curso(&r), "rampa assenta 0");
    f05_rampa_alvo(&r, 1);
    f05_rampa_avancar(&r, 16.0, 1);
    CHECK_HELPER(r.p == 1.0 && !f05_rampa_em_curso(&r), "rampa reduzido snap");
  }
  {
    F05Trecho tr;
    double antes, depois;
    f05_trecho_iniciar(&tr, 48.0, 912.0, F05_DUR_MORF_MS);
    f05_trecho_avancar(&tr, 137.5, 0);
    antes = f05_trecho_valor_B(&tr);
    f05_trecho_retarget_B(&tr, 720.0, F05_DUR_MORF_MS);
    depois = f05_trecho_valor_B(&tr);
    CHECK_HELPER(fabs(depois - antes) < 1e-12, "T0b-R retarget sem salto");
    f05_trecho_avancar(&tr, 500.0, 0);
    CHECK_HELPER(fabs(f05_trecho_valor_B(&tr) - 720.0) < 1e-12 && !f05_trecho_ativo(&tr),
                 "T0b-R destino 720");
  }
  {
    F05Ilha il;
    double frac_meio, cont_meio;
    f05_ilha_iniciar_abrir(&il, 0);
    f05_ilha_avancar(&il, 160.0);
    frac_meio = f05_ilha_caixa_frac(&il);
    cont_meio = f05_ilha_conteudo_alfa_atual(&il);
    CHECK_HELPER(fabs(cont_meio - 0.75) < 1e-9, "ilha conteudo 160ms");
    f05_ilha_iniciar_fechar(&il, 0);
    CHECK_HELPER(fabs(il.dur_ms - 90.0) < 1e-9, "ilha fechar proporcional 180*0.5");
    CHECK_HELPER(fabs(f05_ilha_caixa_frac(&il) - frac_meio) < 1e-12, "ilha fechar sem salto");
    f05_ilha_avancar(&il, 90.0);
    CHECK_HELPER(!il.ativa && f05_ilha_caixa_frac(&il) == 0.0, "ilha fechada");

    f05_ilha_iniciar_abrir(&il, 0);
    f05_ilha_avancar(&il, 320.0);
    f05_ilha_iniciar_fechar(&il, 0);
    f05_ilha_avancar(&il, 120.0);
    frac_meio = f05_ilha_caixa_frac(&il);
    f05_ilha_reabrir(&il, 0.3, 0);
    CHECK_HELPER(il.abrindo && fabs(f05_ilha_caixa_frac(&il) - frac_meio) < 1e-12 &&
                 fabs(f05_ilha_conteudo_alfa_atual(&il) - 0.3) < 1e-12, "ilha reabrir sem salto");
    f05_ilha_iniciar_fechar(&il, 0);
    CHECK_HELPER(il.dur_ms >= 59.9 && fabs(f05_ilha_caixa_frac(&il) - frac_meio) < 1e-12,
                 "ilha fechar logo apos reabrir");

    f05_ilha_iniciar_abrir(&il, 1);
    CHECK_HELPER(f05_ilha_caixa_frac(&il) == 1.0 && f05_ilha_forma_alfa(&il) == 0.0,
                 "ilha reduzido snap caixa");
    f05_ilha_avancar(&il, 60.0);
    CHECK_HELPER(fabs(f05_ilha_forma_alfa(&il) - 0.5) < 1e-9 &&
                 fabs(f05_ilha_conteudo_alfa_atual(&il) - 0.5) < 1e-9,
                 "ilha reduzido fade 60ms");
    f05_ilha_avancar(&il, 60.0);
    CHECK_HELPER(fabs(f05_ilha_forma_alfa(&il) - 1.0) < 1e-9, "ilha reduzido fade 120ms");
  }

  {
    double anterior = 1.0;
    int intermediarios = 0;
    /* A terceira direita encurta a celula da segunda linha. A cauda do
     * titulo nao pode sumir no primeiro quadro, reacender e sumir de novo. */
    for (int w = 424; w >= 184; w -= 8) {
      double a = f05_titulo_anterior(424, w, 184, 388);
      if (a > anterior || fabs(a + f05_titulo_anterior(184, w, 424, 388) - 1.0) > 1e-9)
        return EXIT_FAILURE;
      if (a > 0 && a < 1) intermediarios++;
      anterior = a;
    }
    CHECK_HELPER(intermediarios >= 2 && anterior == 0 && f05_titulo_anterior(424, 420, 184, 388) > 0.95,
                 "titulo passa uma vez ao corte final, nos dois sentidos");
    CHECK_HELPER(f05_titulo_anterior(424, 310, 184, 120) == 0 && f05_titulo_anterior(200, 200, 200, 200) == 0,
                 "titulo que ja cabe e desenhado uma vez");
  }

  /* ===== Validacao linha a linha dos CSVs de referencia quando presentes ===== */
  if (live_csv) {
    if (!verificar_curva_live_csv(live_csv, &live_rows)) return EXIT_FAILURE;
  }
  if (vod_csv) {
    if (!verificar_curva_vod_csv(vod_csv, &vod_rows)) return EXIT_FAILURE;
  }

  printf("f05_mov: %d/%d contratos OK (30 live + 15 vod); %d helpers OK",
         live_checks + vod_checks, 45, helper_checks);
  if (live_csv || vod_csv) {
    printf("; CSV OK (live=%d linhas, vod=%d linhas)", live_rows, vod_rows);
  }
  printf("\n");
  return EXIT_SUCCESS;
}
