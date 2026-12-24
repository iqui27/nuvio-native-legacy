/* Pure C11 contract tests for Wave 0.5A:
 * - hub_referencia.c exact assertions (incl. UINT32_MAX - 99u wraparound)
 * - src/aiohub_mov.h (dt clamp, 120 ms reduced ramp, curves, MV-01..MV-10)
 * - src/aiohub_regras.h (HR-01..04, HM-01..07, HS-01..08, HT-01..03)
 * - src/aiostreams.{h,c} (hasSupportedResources, supportedTypes, disabledReason,
 *   choiceLabels, idempotent aio_health_append_usenet_diag)
 * - src/aiopair.{h,c} (MISSING_NONCE fix, aiopair_generation, aiopair_remaining_s) */

#include "aiohub_mov.h"
#include "aiohub_regras.h"
#include "aiopair.h"
#include "aiostreams.h"
#include "js.h"
#include "rede.h"

#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int nearf(float a, float b, float eps) {
  return fabsf(a - b) <= eps;
}

/* ============================================================================
 * Mock transport for testing aiopair.{h,c} (zero network, deterministic)
 * ============================================================================ */

static const char *gPairRecUrl = "https://pair.invalid";

size_t nv_rec_url_copiar(char *dst, size_t n) {
  if (!dst || !n) return 0u;
  int w = snprintf(dst, n, "%s", gPairRecUrl);
  return (w > 0 && (size_t)w < n) ? (size_t)w : 0u;
}

enum {
  PAIR_MODE_HOLD_THEN_EXPIRE = 0,
  PAIR_MODE_MISSING_NONCE = 1,
  PAIR_MODE_GOOD = 2
};

static atomic_int gPairMode = PAIR_MODE_HOLD_THEN_EXPIRE;
static atomic_int gPairHoldRelease = 0;
static atomic_int gPairInstanceCalls = 0;
static atomic_int gPairClosedCount = 0;
static atomic_int gPairWaitingHit = 0;
static char gCapturedNonce[64];

static char *dup_str(const char *s) {
  size_t n = strlen(s) + 1u;
  char *p = (char *)malloc(n);
  if (p) memcpy(p, s, n);
  return p;
}

int rede_pedir(const RedePedido *q, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->status = 200;
  r->erro = REDE_OK;
  if (strstr(q->url, "/v1/aiopair/")) {
    char op[24] = {0};
    js_texto_raiz(q->corpo, "op", op, sizeof op);
    if (!strcmp(op, "create")) {
      gCapturedNonce[0] = '\0';
      js_texto_raiz(q->corpo, "nonce", gCapturedNonce, sizeof gCapturedNonce);
      r->corpo = dup_str("{\"state\":\"waiting\"}");
    } else if (!strcmp(op, "take")) {
      int mode = atomic_load(&gPairMode);
      if (mode == PAIR_MODE_HOLD_THEN_EXPIRE) {
        atomic_store(&gPairWaitingHit, 1);
        while (!atomic_load(&gPairHoldRelease)) {
          /* Wait for test thread to finish checking aiopair_remaining_s. */
        }
        r->status = 410;
        r->corpo = NULL;
      } else if (mode == PAIR_MODE_MISSING_NONCE) {
        r->corpo = dup_str("{\"origin\":\"https://instance.invalid\","
                           "\"uuid\":\"sample-uuid\",\"password\":\"synthetic-" "password\"}");
      } else {
        char payload[512];
        snprintf(payload, sizeof payload,
                 "{\"origin\":\"https://instance.invalid\",\"uuid\":\"sample-uuid\","
                 "\"password\":\"synthetic-" "password\",\"nonce\":\"%s\"}",
                 gCapturedNonce);
        r->corpo = dup_str(payload);
      }
    } else if (!strcmp(op, "result")) {
      char st[32] = {0};
      js_texto_raiz(q->corpo, "state", st, sizeof st);
      char resp[64];
      snprintf(resp, sizeof resp, "{\"state\":\"%s\"}", st);
      r->corpo = dup_str(resp);
    } else if (!strcmp(op, "close")) {
      r->corpo = dup_str("{\"state\":\"closed\"}");
      atomic_fetch_add(&gPairClosedCount, 1);
    }
  } else {
    atomic_fetch_add(&gPairInstanceCalls, 1);
    r->corpo = dup_str("{\"success\":true,\"data\":{\"userData\":{\"presets\":[{\"type\":\"Torrentio\"}]}}}");
  }
  return 0;
}

void rede_resposta_limpar(RedeResposta *r) {
  free(r->corpo);
  free(r->cabecalhos);
  memset(r, 0, sizeof *r);
}

/* ============================================================================
 * 1. Exact hub_referencia.c contract checks (including UINT32_MAX - 99u)
 * ============================================================================ */

static void __attribute__((unused)) nntpCredUri(char *out, size_t n, const char *user, const char *pass, const char *authority) {
  size_t used = (size_t)snprintf(out, n, "nntps://");
  used += (size_t)snprintf(out + used, n - used, "%s", user);
  used += (size_t)snprintf(out + used, n - used, ":");
  used += (size_t)snprintf(out + used, n - used, "%s", pass);
  used += (size_t)snprintf(out + used, n - used, "@");
  (void)snprintf(out + used, n - used, "%s", authority);
}

static void test_hub_referencia_contratos(void) {
  /* Resource checklist: matches hub_referencia.c lines 69-73 */
  HubChecklistEstado ck;
  hubChecklistReset(&ck);
  ck.ativosMask = 1u; /* stream only */
  ck.suporteMask = 7u; /* stream | meta | catalog */
  ck.suporteConfirmado = 1;
  assert(hubChecklistAlternarRecurso(&ck, 0u, 0) == HUB_CHECK_ULTIMO && ck.ativosMask == 1u);
  assert(hubChecklistAlternarRecurso(&ck, 4u, 0) == HUB_CHECK_NAO_SUPORTADO && ck.ativosMask == 1u);
  assert(hubChecklistAlternarRecurso(&ck, 2u, 1) == HUB_CHECK_SOMENTE_LEITURA && ck.ativosMask == 1u);
  assert(hubChecklistAlternarRecurso(&ck, 2u, 0) == HUB_CHECK_ALTERADO && ck.ativosMask == 5u);

  /* Repeat throttle: matches hub_referencia.c line 74 */
  HubRepeatThrottle rt;
  hubRepeatReset(&rt);
  assert(hubRepeatPermitir(&rt, HUB_DIR_DOWN, 0u, 0) == 1);
  assert(hubRepeatPermitir(&rt, HUB_DIR_DOWN, 124u, 1) == 0);
  assert(hubRepeatPermitir(&rt, HUB_DIR_DOWN, 125u, 1) == 1);

  /* Debounce: matches hub_referencia.c lines 75-76 */
  HubDebounce db;
  hubDebounceReset(&db, HUB_MOV_DEBOUNCE_MS);
  hubDebounceDigitar(&db, 0u);
  hubDebounceDigitar(&db, 100u);
  assert(!hubDebounceFiltrar(&db, 249u));
  assert(hubDebounceFiltrar(&db, 250u));
  assert(!hubDebounceFiltrar(&db, 251u));

  /* Skeleton generation & 32-bit wraparound: matches hub_referencia.c lines 77-81 */
  HubSkeletonAnim sk;
  hubSkeletonReset(&sk);
  uint32_t a = hubSkeletonAbrir(&sk, 0u);
  hubSkeletonFechar(&sk);
  uint32_t b = hubSkeletonAbrir(&sk, UINT32_MAX - 99u);
  assert(!hubSkeletonAceitar(&sk, a));
  assert(hubSkeletonAceitar(&sk, b));
  assert(!hubSkeletonAceitar(&sk, b));
  assert(!hubSkeletonRevelar(&sk, 199u));
  assert(hubSkeletonRevelar(&sk, 200u));
  assert(!hubSkeletonRevelar(&sk, 201u));
}

/* ============================================================================
 * 2. Motion Primitives & MV-01..MV-10 (normal + reduced 120 ms + wraparound)
 * ============================================================================ */

static void test_mov_primitivas_e_curvas(void) {
  /* hubDtSanitizar */
  assert(hubDtSanitizar(-1.0f) == 0.0f);
  assert(hubDtSanitizar(0.016f) == 0.016f);
  assert(hubDtSanitizar(0.25f) == 0.05f);
  assert(hubDtSanitizar(NAN) == 0.0f);
  assert(hubDtSanitizar(INFINITY) == 0.0f);
  assert(hubDtSanitizar(-INFINITY) == 0.0f);

  /* hubRampa: FPS invariance and real 120 ms in reduced motion (NO instant snap!) */
  float rNorm = hubRampa(0.0f, 1.0f, 0.05f, 200.0f, 0);
  assert(nearf(rNorm, 0.25f, 0.001f));
  float rRed1 = hubRampa(0.0f, 1.0f, 0.03f, 320.0f, 1);
  assert(nearf(rRed1, 0.25f, 0.001f)); /* 30ms / 120ms = 0.25, NOT 1.0! */
  float rRed2 = hubRampa(rRed1, 1.0f, 0.03f, 320.0f, 1);
  assert(nearf(rRed2, 0.50f, 0.001f));
  float rRedDone = hubRampa(rRed2, 1.0f, 0.05f, 320.0f, 1);
  rRedDone = hubRampa(rRedDone, 1.0f, 0.02f, 320.0f, 1);
  assert(nearf(rRedDone, 1.0f, 0.001f));
  float rDown = hubRampa(1.0f, 0.0f, 0.03f, 140.0f, 1);
  assert(nearf(rDown, 0.75f, 0.001f));

  /* FPS invariance: 60 fps vs 120 fps over 120 ms */
  float p60 = 0.0f, p120 = 0.0f;
  for (int i = 0; i < 6; i++) p60 = hubRampa(p60, 1.0f, 0.02f, 240.0f, 0);
  for (int i = 0; i < 12; i++) p120 = hubRampa(p120, 1.0f, 0.01f, 240.0f, 0);
  assert(nearf(p60, 0.5f, 0.002f) && nearf(p120, 0.5f, 0.002f));

  /* Pure curves */
  assert(hubMovExpoOut(-0.5f) == 0.0f && hubMovExpoOut(0.0f) == 0.0f);
  assert(hubMovExpoOut(1.0f) == 1.0f && hubMovExpoOut(2.0f) == 1.0f);
  assert(nearf(hubMovExpoOut(0.5f), 1.0f - powf(2.0f, -5.0f), 0.0001f));

  assert(hubMovCubicFocus(0.0f) == 0.0f && hubMovCubicFocus(1.0f) == 1.0f);
  assert(hubMovCubicFocus(0.5f) > 0.80f && hubMovCubicFocus(0.5f) < 0.99f);

  assert(hubMovCubicExit(0.0f) == 0.0f && hubMovCubicExit(1.0f) == 1.0f);
  assert(hubMovCubicExit(0.5f) > 0.10f && hubMovCubicExit(0.5f) < 0.45f);

  assert(hubMovBackOut(0.0f) == 0.0f && hubMovBackOut(1.0f) == 1.0f);
  assert(hubMovBackOut(0.5f) > 1.0f); /* back-out intentionally overshoots >1 */

  /* MV-02 stagger helper */
  assert(hubMovCascataAlfa(0.01f, 1, 0) == 0.0f); /* before 34 ms stagger */
  assert(hubMovCascataAlfa(0.05f, 0, 0) > hubMovCascataAlfa(0.05f, 2, 0));
  assert(nearf(hubMovCascataAlfa(0.06f, 5, 1), 0.5f, 0.001f)); /* reduced: 120 ms, no stagger */
}

static void test_mv01_throttle(void) {
  HubRepeatThrottle rt;
  hubRepeatReset(&rt);
  /* 4 directions + reset on !repeat + direction change + wraparound */
  assert(hubRepeatPermitir(&rt, HUB_DIR_LEFT, UINT32_MAX - 50u, 0) == 1);
  assert(hubRepeatPermitir(&rt, HUB_DIR_LEFT, 73u, 1) == 0);   /* elapsed 124 */
  assert(hubRepeatPermitir(&rt, HUB_DIR_LEFT, 74u, 1) == 1);   /* elapsed 125 */
  assert(hubRepeatPermitir(&rt, HUB_DIR_RIGHT, 80u, 1) == 1);  /* dir changed -> immediate */
  assert(hubRepeatPermitir(&rt, HUB_DIR_RIGHT, 90u, 0) == 1);  /* !repeat -> immediate */
  assert(hubRepeatPermitir(&rt, HUB_DIR_UP, 95u, 1) == 1);
  assert(hubRepeatPermitir(&rt, HUB_DIR_UP, 150u, 1) == 0);
  assert(hubRepeatPermitir(&rt, HUB_DIR_NONE, 200u, 0) == 0);
}

static void test_mv03_toggle_e_tremor(void) {
  /* Standalone shake curve */
  assert(hubShakeOffset(0.0f, 0) == 0.0f);
  assert(nearf(hubShakeOffset(0.020f, 0), 4.0f, 0.05f));  /* 1/4 cycle = +4 px */
  assert(nearf(hubShakeOffset(0.060f, 0), -4.0f, 0.05f)); /* 3/4 cycle = -4 px */
  assert(hubShakeOffset(0.240f, 0) == 0.0f);
  assert(hubShakeOffset(0.020f, 1) == 0.0f); /* zero in reduced motion */

  /* Normal toggle 180 ms + kicker 120 ms + shake 240 ms */
  HubToggleAnim ta;
  hubToggleAnimReset(&ta);
  hubToggleSync(&ta, 1u, 0); /* first sync settles at 0 */
  assert(nearf(hubToggleValor(&ta, 1u, 0, 0), 0.0f, 0.001f));
  hubToggleSync(&ta, 1u, 1); /* start 0->1 */
  hubToggleNotificarContagem(&ta, 1);
  hubToggleNotificarContagem(&ta, 2);
  assert(ta.kickerAlfa == 0.0f);

  hubToggleAtualizar(&ta, 0.045f, 0); /* 45 ms: 25% linear */
  float vMid = hubToggleValor(&ta, 1u, 1, 0);
  assert(vMid > 0.25f && vMid < 1.0f); /* cubic focus accelerates fast */
  assert(hubToggleKnobDx(&ta, 1u, 1, 0) > 6.5f && hubToggleKnobDx(&ta, 1u, 1, 0) < 26.0f);
  assert(nearf(ta.kickerAlfa, 45.0f / 120.0f, 0.01f));

  for (int i = 0; i < 4; i++) hubToggleAtualizar(&ta, 0.045f, 0);
  assert(nearf(hubToggleValor(&ta, 1u, 1, 0), 1.0f, 0.001f));
  assert(nearf(hubToggleKnobDx(&ta, 1u, 1, 0), 26.0f, 0.01f));
  assert(nearf(ta.kickerAlfa, 1.0f, 0.001f));

  /* HR-02 shake normal vs reduced */
  hubToggleTremer(&ta, 1u, 0);
  hubToggleAtualizar(&ta, 0.020f, 0);
  assert(nearf(hubToggleShakePx(&ta, 1u, 0), 4.0f, 0.1f));
  assert(hubToggleShakePx(&ta, 1u, 1) == 0.0f);
  for (int i = 0; i < 6; i++) hubToggleAtualizar(&ta, 0.045f, 0);
  assert(hubToggleShakePx(&ta, 1u, 0) == 0.0f);

  /* Reduced motion toggle: 120 ms real linear, NO snap, NO shake */
  hubToggleSync(&ta, 2u, 0);
  hubToggleSync(&ta, 2u, 1);
  hubToggleTremer(&ta, 2u, 1);
  hubToggleAtualizar(&ta, 0.030f, 1);
  assert(nearf(hubToggleValor(&ta, 2u, 1, 1), 0.25f, 0.001f)); /* 30/120 ms */
  assert(hubToggleShakePx(&ta, 2u, 1) == 0.0f);
  for (int i = 0; i < 3; i++) hubToggleAtualizar(&ta, 0.030f, 1);
  assert(nearf(hubToggleValor(&ta, 2u, 1, 1), 1.0f, 0.001f));
}

static void test_mv04_chip_strip_e_debounce(void) {
  /* Wraparound debounce */
  HubDebounce db;
  hubDebounceReset(&db, 150u);
  hubDebounceDigitar(&db, UINT32_MAX - 50u);
  assert(!hubDebounceFiltrar(&db, 98u)); /* elapsed 149 */
  assert(hubDebounceFiltrar(&db, 99u));  /* elapsed 150 */
  assert(!hubDebounceFiltrar(&db, 100u));

  /* Chip strip: mola de rolagem do app em normal, instant jump in reduced */
  HubChipStripAnim cs;
  hubChipStripReset(&cs);
  hubChipStripIrPara(&cs, 0.0f, 0);
  hubChipStripIrPara(&cs, 240.0f, 0);
  hubChipStripAtualizar(&cs, 0.048f, 0);
  assert(cs.atualX > 10.0f && cs.atualX < 120.0f);
  /* Outra seta no meio: segue da posicao e da velocidade em que esta. */
  float xAntes = cs.atualX, vAntes = cs.velX;
  hubChipStripIrPara(&cs, 300.0f, 0);
  assert(cs.atualX == xAntes && cs.velX == vAntes && vAntes > 0.0f);
  for (int i = 0; i < 20; i++) hubChipStripAtualizar(&cs, 0.048f, 0);
  assert(nearf(cs.atualX, 300.0f, 0.01f) && cs.prog == 1.0f);

  /* Reduced: strip jumps immediately; list crossfades over 120 ms (60 out + 60 in) */
  hubChipStripIrPara(&cs, 480.0f, 1);
  assert(nearf(cs.atualX, 480.0f, 0.01f));
  hubChipStripTrocarLista(&cs);
  hubChipStripAtualizar(&cs, 0.030f, 1);
  assert(nearf(hubChipStripListaAlfa(&cs, 1), 0.5f, 0.01f));
  hubChipStripAtualizar(&cs, 0.030f, 1);
  assert(nearf(hubChipStripListaAlfa(&cs, 1), 0.0f, 0.01f));
  hubChipStripAtualizar(&cs, 0.030f, 1);
  assert(nearf(hubChipStripListaAlfa(&cs, 1), 0.5f, 0.01f));
  hubChipStripAtualizar(&cs, 0.030f, 1);
  assert(nearf(hubChipStripListaAlfa(&cs, 1), 1.0f, 0.01f));

  /* Trocar de novo com a lista ja apagada nao a acende por um quadro. */
  hubChipStripTrocarLista(&cs);
  for (int i = 0; i < 3; i++) hubChipStripAtualizar(&cs, 0.048f, 0);
  float aMeio = hubChipStripListaAlfa(&cs, 0);
  hubChipStripTrocarLista(&cs);
  assert(nearf(hubChipStripListaAlfa(&cs, 0), aMeio, 0.0001f) && aMeio < 0.5f);
}

static void test_mv05_pergunta(void) {
  HubPerguntaAnim p;
  hubPerguntaAnimReset(&p);
  assert(!hubPerguntaVisivel(&p) && !hubPerguntaFocoAtivo(&p));

  /* Normal open: mola das folhas (w 16, z .85), dy 24->0, veil Glass 0.45 / Solid 0.42 */
  hubPerguntaAnimAbrir(&p);
  hubPerguntaAnimAtualizar(&p, 0.016f, 0);
  assert(p.alfa > 0.01f && p.alfa < 0.10f);
  assert(!hubPerguntaFocoAtivo(&p));
  assert(p.dy > 12.0f && p.dy < 24.0f);

  for (int i = 0; i < 6; i++) hubPerguntaAnimAtualizar(&p, 0.016f, 0);
  assert(p.alfa > 0.5f && hubPerguntaFocoAtivo(&p));

  /* Fechar no meio: parte de onde esta, sem salto. */
  { HubPerguntaAnim m = p;
    hubPerguntaAnimFechar(&m);
    hubPerguntaAnimAtualizar(&m, 0.001f, 0);
    assert(nearf(m.alfa, p.alfa, 0.02f) && nearf(m.dy, p.dy, 0.5f)); }

  for (int i = 0; i < 20; i++) {
    hubPerguntaAnimAtualizar(&p, 0.040f, 0);
    assert(p.alfa <= 1.0f);
  }
  assert(nearf(p.alfa, 1.0f, 0.001f) && nearf(p.dy, 0.0f, 0.01f));
  assert(nearf(hubPerguntaVeuAlfa(&p, 1), 0.45f, 0.001f));
  assert(nearf(hubPerguntaVeuAlfa(&p, 0), 0.42f, 0.001f));

  /* Normal close: o dobro da entrada (w 30) */
  hubPerguntaAnimFechar(&p);
  assert(!hubPerguntaFocoAtivo(&p));
  hubPerguntaAnimAtualizar(&p, 0.016f, 0);
  assert(p.alfa > 0.80f && p.alfa < 1.0f && p.dy > 0.0f);
  for (int i = 0; i < 12; i++) hubPerguntaAnimAtualizar(&p, 0.035f, 0);
  assert(nearf(p.alfa, 0.0f, 0.001f) && !hubPerguntaVisivel(&p));

  /* Reduced: 120 ms real linear alpha, dy == 0 */
  hubPerguntaAnimAbrir(&p);
  hubPerguntaAnimAtualizar(&p, 0.030f, 1);
  assert(nearf(p.alfa, 0.25f, 0.001f) && p.dy == 0.0f && !hubPerguntaFocoAtivo(&p));
  hubPerguntaAnimAtualizar(&p, 0.045f, 1);
  assert(nearf(p.alfa, 0.625f, 0.001f) && p.dy == 0.0f && hubPerguntaFocoAtivo(&p));
  hubPerguntaAnimFechar(&p);
  hubPerguntaAnimAtualizar(&p, 0.030f, 1);
  assert(nearf(p.alfa, 0.375f, 0.001f) && p.dy == 0.0f);
}

static void test_mv06_health(void) {
  HubHealthAnim h;
  hubHealthAnimReset(&h);
  hubHealthAnimIniciar(&h);

  /* Normal spin 900 ms/rev -> 450 ms = 180 deg */
  for (int i = 0; i < 9; i++) hubHealthAnimAtualizar(&h, 0.050f, 0);
  assert(nearf(h.spinDeg, 180.0f, 0.2f));
  assert(hubHealthSpinRad(&h, 0) > 3.10f && hubHealthSpinRad(&h, 0) < 3.18f);
  assert(hubHealthSpinRad(&h, 1) == 0.0f); /* stopped in reduced */

  /* Result: dot 0.5->1 com a mola do selo (passa de 1 e volta), count 120 ms, bar 240 ms expo */
  hubHealthAnimConcluir(&h, 0.8f, 0);
  hubHealthAnimAtualizar(&h, 0.050f, 0);
  hubHealthAnimAtualizar(&h, 0.050f, 0);
  assert(hubHealthDotEscala(&h, 0) > 0.7f && hubHealthDotEscala(&h, 0) < 1.0f);
  assert(nearf(hubHealthDotEscala(&h, 1), 1.0f, 0.001f)); /* reduced: scale stays 1, alpha only */
  assert(hubHealthBarraValor(&h) > 0.6f && hubHealthBarraValor(&h) < 0.8f);
  assert(nearf(hubHealthCountAlfa(&h), 100.0f / 120.0f, 0.01f));

  hubHealthAnimAtualizar(&h, 0.050f, 0);
  assert(nearf(hubHealthDotAlfa(&h), 1.0f, 0.001f)); /* a cor nao espera o repique */
  hubHealthAnimAtualizar(&h, 0.050f, 0);
  assert(hubHealthDotEscala(&h, 0) > 1.0f); /* 200 ms: o repique */
  for (int i = 0; i < 6; i++) hubHealthAnimAtualizar(&h, 0.050f, 0);
  assert(nearf(hubHealthDotEscala(&h, 0), 1.0f, 0.001f));
  assert(nearf(hubHealthBarraValor(&h), 0.8f, 0.001f));
  assert(nearf(hubHealthCountAlfa(&h), 1.0f, 0.001f));

  /* Reduced spin stays 0, dot ramps over 120 ms */
  hubHealthAnimIniciar(&h);
  hubHealthAnimAtualizar(&h, 0.050f, 1);
  assert(h.spinDeg == 0.0f);
  hubHealthAnimConcluir(&h, 1.0f, 1);
  hubHealthAnimAtualizar(&h, 0.030f, 1);
  assert(nearf(hubHealthDotAlfa(&h), 0.25f, 0.001f));
  assert(nearf(hubHealthDotEscala(&h, 1), 1.0f, 0.001f));
}

static void test_mv07_pair(void) {
  HubPairAnim pa;
  hubPairAnimReset(&pa);
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_WAITING);

  /* Pulse 1.2s alpha 0.4..1.0; fixed 1.0 in reduced */
  assert(nearf(hubPairPulsoAlfa(&pa, 0), 1.0f, 0.01f));
  for (int i = 0; i < 12; i++) hubPairAnimAtualizar(&pa, 0.050f, 0); /* 0.6s = half period */
  assert(nearf(hubPairPulsoAlfa(&pa, 0), 0.4f, 0.01f));
  assert(nearf(hubPairPulsoAlfa(&pa, 1), 1.0f, 0.001f));

  /* SYNCED: QR out 140 ms linear, check com a mola do selo 0.6->1, steps 80 ms cascade */
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_SYNCED);
  hubPairAnimAtualizar(&pa, 0.050f, 0);
  hubPairAnimAtualizar(&pa, 0.020f, 0); /* 70 ms */
  assert(nearf(hubPairQrContraste(&pa), 0.5f, 0.01f));
  assert(hubPairCheckEscala(&pa, 0) > 0.6f && hubPairCheckEscala(&pa, 0) < 1.0f);
  assert(hubPairPassoAlfa(&pa, 0, 0) > 0.0f);
  assert(hubPairPassoAlfa(&pa, 1, 0) == 0.0f); /* step 1 starts at 80 ms */
  hubPairAnimAtualizar(&pa, 0.050f, 0); /* 120 ms */
  assert(hubPairPassoAlfa(&pa, 1, 0) > 0.0f);
  assert(hubPairPassoAlfa(&pa, 2, 0) == 0.0f); /* step 2 starts at 160 ms */
  for (int i = 0; i < 12; i++) hubPairAnimAtualizar(&pa, 0.050f, 0);
  assert(nearf(hubPairQrContraste(&pa), 0.0f, 0.001f));
  assert(nearf(hubPairCheckEscala(&pa, 0), 1.0f, 0.001f));
  assert(nearf(hubPairPassoAlfa(&pa, 2, 0), 1.0f, 0.001f));

  /* EXPIRED: QR fades to 0.24 over 200 ms linear (120 ms in reduced) */
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_WAITING);
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_EXPIRED);
  hubPairAnimAtualizar(&pa, 0.050f, 0);
  hubPairAnimAtualizar(&pa, 0.050f, 0); /* 100 ms = 50% of 200 ms */
  assert(nearf(hubPairQrContraste(&pa), 0.62f, 0.01f));
  hubPairAnimAtualizar(&pa, 0.050f, 0);
  hubPairAnimAtualizar(&pa, 0.050f, 0); /* 200 ms */
  assert(nearf(hubPairQrContraste(&pa), 0.24f, 0.005f));

  /* Reduced SYNCED: 120 ms linear alpha, no scale change */
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_WAITING);
  hubPairAnimDefinirFase(&pa, HUB_PAIR_ANIM_SYNCED);
  hubPairAnimAtualizar(&pa, 0.030f, 1);
  assert(nearf(hubPairCheckAlfa(&pa, 1), 0.25f, 0.01f));
  assert(nearf(hubPairCheckEscala(&pa, 1), 1.0f, 0.001f));
  assert(nearf(hubPairQrContraste(&pa), 0.75f, 0.01f));
}

static void test_mv08_toast(void) {
  HubToastAnim t;
  hubToastAnimReset(&t);

  /* Wraparound: start at UINT32_MAX - 100u */
  uint32_t t0 = UINT32_MAX - 100u;
  hubToastAnimMostrar(&t, "Primeiro aviso", 0, t0, 0);
  HubToastVisual v0 = hubToastAnimAvaliar(&t, t0, 0);
  assert(v0.visivel && nearf(v0.alfa, 0.0f, 0.001f) && nearf(v0.dy, 16.0f, 0.01f));
  assert(nearf(v0.baseY, 1048.0f, 0.01f));

  /* 120 ms after t0 (crossed UINT32_MAX!) */
  HubToastVisual vMid = hubToastAnimAvaliar(&t, t0 + 120u, 0);
  assert(vMid.visivel && vMid.alfa > 0.5f && vMid.dy < 8.0f && vMid.baseY > 1032.0f);

  /* Steady hold at 2000 ms */
  HubToastVisual vHold = hubToastAnimAvaliar(&t, t0 + 2000u, 0);
  assert(vHold.visivel && nearf(vHold.alfa, 1.0f, 0.001f) && nearf(vHold.baseY, 1032.0f, 0.001f));

  /* Replacement triggers crossfade without vertical slide */
  hubToastAnimMostrar(&t, "Segundo aviso", 1, t0 + 2100u, 0);
  assert(t.ttlMs == 8000u);
  HubToastVisual vSub = hubToastAnimAvaliar(&t, t0 + 2160u, 0);
  assert(vSub.visivel && vSub.substituindo && nearf(vSub.alfa, 0.5f, 0.01f) &&
         nearf(vSub.anteriorAlfa, 0.5f, 0.01f) && vSub.dy == 0.0f);

  /* Exit after 8000 ms over 180 ms linear */
  HubToastVisual vOut = hubToastAnimAvaliar(&t, t0 + 2100u + 8090u, 0);
  assert(vOut.visivel && nearf(vOut.alfa, 0.5f, 0.01f));
  HubToastVisual vGone = hubToastAnimAvaliar(&t, t0 + 2100u + 8180u, 0);
  assert(!vGone.visivel && !t.ativo);

  /* Reduced motion: 120 ms pure alpha, dy == 0 */
  hubToastAnimMostrar(&t, "Reduzido", 0, 1000u, 1);
  HubToastVisual vRed = hubToastAnimAvaliar(&t, 1060u, 1);
  assert(vRed.visivel && nearf(vRed.alfa, 0.5f, 0.01f) && vRed.dy == 0.0f &&
         nearf(vRed.baseY, 1032.0f, 0.001f));
}

static void test_mv09_skeleton_e_mv10_wizard(void) {
  /* MV-09 crossfade + focus lock */
  HubSkeletonAnim sk;
  hubSkeletonReset(&sk);
  uint32_t g = hubSkeletonAbrir(&sk, 500u);
  assert(hubSkeletonFocoBloqueado(&sk) == 1);
  assert(nearf(hubSkeletonAlfaEsqueleto(&sk), 1.0f, 0.001f));
  assert(nearf(hubSkeletonAlfaConteudo(&sk), 0.0f, 0.001f));
  assert(hubSkeletonAceitar(&sk, g) == 1);
  hubSkeletonAtualizar(&sk, 0.050f, 750u, 0); /* 250 ms < 300 ms */
  assert(hubSkeletonFocoBloqueado(&sk) == 1);
  hubSkeletonAtualizar(&sk, 0.050f, 800u, 0); /* 300 ms: reveals & fades 50/200 */
  assert(hubSkeletonFocoBloqueado(&sk) == 0);
  assert(nearf(hubSkeletonAlfaConteudo(&sk), 0.25f, 0.01f));
  assert(nearf(hubSkeletonAlfaEsqueleto(&sk), 0.75f, 0.01f));
  for (int i = 0; i < 3; i++) hubSkeletonAtualizar(&sk, 0.050f, 900u, 0);
  assert(nearf(hubSkeletonAlfaConteudo(&sk), 1.0f, 0.001f));
  assert(nearf(hubSkeletonAlfaEsqueleto(&sk), 0.0f, 0.001f));

  /* MV-09 reduced: 120 ms linear crossfade */
  uint32_t g2 = hubSkeletonAbrir(&sk, 1000u);
  assert(hubSkeletonAceitar(&sk, g2) == 1);
  hubSkeletonAtualizar(&sk, 0.030f, 1300u, 1);
  assert(nearf(hubSkeletonAlfaConteudo(&sk), 0.25f, 0.01f));

  /* MV-10 wizard forward (+1), backward (-1), reduced (120 ms alpha, dx == 0) */
  HubWizardAnim wz;
  hubWizardAnimReset(&wz, 0);
  hubWizardAnimTrocar(&wz, 1, +1);
  hubWizardAnimAtualizar(&wz, 0.044f, 0); /* 20% of 220 ms */
  assert(hubWizardEntraDx(&wz, 0) > 0.0f && hubWizardSaiDx(&wz, 0) < 0.0f);
  /* a fusao acompanha o deslize sem trocar metade da tela no primeiro quadro */
  assert(hubWizardSaiAlfa(&wz, 0) > 0.25f && hubWizardEntraAlfa(&wz, 0) < 0.25f);
  hubWizardAnimAtualizar(&wz, 0.044f, 0); /* 40%: os dois textos nunca a meio tom juntos */
  assert(hubWizardSaiAlfa(&wz, 0) < 0.15f && hubWizardEntraAlfa(&wz, 0) < 0.35f);
  for (int i = 0; i < 5; i++) hubWizardAnimAtualizar(&wz, 0.044f, 0);
  assert(!wz.ativo && hubWizardEntraDx(&wz, 0) == 0.0f);

  hubWizardAnimTrocar(&wz, 0, -1); /* back inverts direction */
  hubWizardAnimAtualizar(&wz, 0.044f, 0);
  assert(hubWizardEntraDx(&wz, 0) < 0.0f && hubWizardSaiDx(&wz, 0) > 0.0f);
  /* desistir no meio: cada passo parte da pose em que estava */
  float volta = hubWizardSaiAlfa(&wz, 0), voltaDx = hubWizardSaiDx(&wz, 0);
  hubWizardAnimTrocar(&wz, 1, +1);
  assert(wz.passoAtual == 1 && wz.passoAnterior == 0);
  assert(nearf(hubWizardEntraAlfa(&wz, 0), volta, 0.001f) && nearf(hubWizardEntraDx(&wz, 0), voltaDx, 0.001f));
  for (int i = 0; i < 6; i++) hubWizardAnimAtualizar(&wz, 0.044f, 0);
  assert(!wz.ativo);
  assert(hubWizardEntraDx(&wz, 1) == 0.0f && hubWizardSaiDx(&wz, 1) == 0.0f);

  hubWizardAnimTrocar(&wz, 2, +1);
  hubWizardAnimAtualizar(&wz, 0.030f, 1);
  assert(nearf(hubWizardSaiAlfa(&wz, 1), 0.50f, 0.01f));
  assert(hubWizardEntraAlfa(&wz, 1) == 0.0f);
  assert(hubWizardEntraDx(&wz, 1) == 0.0f);
}

/* ============================================================================
 * 3. aiohub_regras.h + aiostreams.c parser/Usenet contracts
 * ============================================================================ */

static void test_regras_checklist_e_parser_status(void) {
  const char *statusJson =
    "{\"data\":{\"presets\":["
      "{\"type\":\"p_absent\",\"name\":\"Absent Resources\"},"
      "{\"type\":\"p_empty\",\"name\":\"Empty Resources\",\"supportedResources\":[],"
        "\"supportedTypes\":[\"movie\",\"anime\"],"
        "\"DISABLED\":{\"disabled\":true,\"reason\":\"Disabled by host admin\"}},"
      "{\"type\":\"p_full\",\"name\":\"Torrentio\",\"category\":\"Debrid\","
        "\"description\":\"Fast torrent streams\",\"builtin\":true,"
        "\"supportedResources\":[\"stream\",\"catalog\"],"
        "\"supportedTypes\":[\"movie\",\"series\"],"
        "\"options\":[{\"id\":\"lang\",\"name\":\"Language\",\"type\":\"multi-select\","
          "\"required\":true,\"constraints\":{\"min\":1,\"max\":2},"
          "\"options\":[{\"value\":\"pt\",\"label\":\"Portugues\"},{\"value\":\"en\",\"label\":\"English\"},\"es\"]}]}"
    "]}}";

  AioStatusCatalog *cat = (AioStatusCatalog *)calloc(1, sizeof *cat);
  assert(cat != NULL);
  assert(aio_status_catalog(statusJson, cat) == 1 && cat->nPresets == 3);

  /* Strict distinction: absent supportedResources vs empty [] */
  const AioMarketplacePreset *pAbsent = &cat->presets[0];
  const AioMarketplacePreset *pEmpty = &cat->presets[1];
  const AioMarketplacePreset *pFull = &cat->presets[2];

  assert(pAbsent->hasSupportedResources == 0 && pAbsent->nResources == 0);
  assert(pEmpty->hasSupportedResources == 1 && pEmpty->nResources == 0);
  assert(pEmpty->hasSupportedTypes == 1 && pEmpty->nTypes == 2);
  assert(pEmpty->supportedTypesMask == (AIO_MTYPE_MOVIE | AIO_MTYPE_ANIME));
  assert(pEmpty->disabled == 1 && !strcmp(pEmpty->disabledReason, "Disabled by host admin"));

  assert(pFull->hasSupportedResources == 1 && pFull->nResources == 2);
  assert(pFull->supportedTypesMask == (AIO_MTYPE_MOVIE | AIO_MTYPE_SERIES));
  assert(pFull->nOptions == 1 && pFull->options[0].nChoices == 3);
  assert(!strcmp(pFull->options[0].choices[0], "pt") &&
         !strcmp(pFull->options[0].choiceLabels[0], "Portugues"));
  assert(!strcmp(pFull->options[0].choices[1], "en") &&
         !strcmp(pFull->options[0].choiceLabels[1], "English"));
  assert(!strcmp(pFull->options[0].choices[2], "es") &&
         !strcmp(pFull->options[0].choiceLabels[2], "es"));

  /* HR-04: absent supportedResources -> all 5 resources stay open/supported */
  HubChecklistEstado ck;
  hubChecklistReset(&ck);
  hubChecklistAplicarPreset(&ck, pAbsent);
  assert(ck.suporteConfirmado == 0);
  assert(hubChecklistContarDisponiveis(&ck) == 5u);
  for (unsigned i = 0; i < 5u; i++) assert(hubChecklistRecursoSuportado(&ck, i) == 1);

  /* Confirmed empty [] -> suporteConfirmado == 1, 0 supported -> toggling blocked */
  hubChecklistAplicarPreset(&ck, pEmpty);
  assert(ck.suporteConfirmado == 1 && ck.suporteMask == 0u);
  assert(hubChecklistContarDisponiveis(&ck) == 0u);
  assert(hubChecklistAlternarRecurso(&ck, HUB_RES_STREAM, 0) == HUB_CHECK_NAO_SUPORTADO);

  /* Unknown string preservation across JSON load -> toggle -> serialize */
  hubChecklistAplicarPreset(&ck, pFull);
  const char *origRes = "[\"stream\",\"custom_extra_res\",\"catalog\"]";
  assert(hubChecklistCarregarRecursosJson(&ck, origRes, strlen(origRes)) == 1);
  assert(ck.ativosMask == ((1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG)));
  assert(ck.nDesconhecidos == 1 && !strcmp(ck.desconhecidos[0], "custom_extra_res"));
  assert(hubChecklistAlternarRecurso(&ck, HUB_RES_META, 0) == HUB_CHECK_NAO_SUPORTADO);
  assert(hubChecklistAlternarRecurso(&ck, HUB_RES_CATALOG, 0) == HUB_CHECK_ALTERADO);
  assert(hubChecklistAlternarRecurso(&ck, HUB_RES_STREAM, 0) == HUB_CHECK_ULTIMO);

  char outJson[256];
  size_t n = hubChecklistSerializarRecursosJson(&ck, outJson, sizeof outJson);
  assert(n > 0u && !strcmp(outJson, "[\"stream\",\"custom_extra_res\"]"));

  /* Codex P1-1: lossless patch preserves 20+ unknown entries including >300-byte entry byte-for-byte */
  {
    char longTok[340];
    memset(longTok, 'z', 330u);
    longTok[330] = '\0';
    char orig20[4096];
    size_t pos = (size_t)snprintf(orig20, sizeof orig20, "[\"stream\"");
    for (int i = 1; i <= 19; i++) {
      pos += (size_t)snprintf(orig20 + pos, sizeof orig20 - pos, ",\"u%d\"", i);
    }
    pos += (size_t)snprintf(orig20 + pos, sizeof orig20 - pos, ",\"%s\"]", longTok);

    HubChecklistEstado ck20;
    hubChecklistReset(&ck20);
    assert(hubChecklistCarregarRecursosJson(&ck20, orig20, pos) == 1);
    assert(ck20.ativosMask == (1u << HUB_RES_STREAM));
    assert(ck20.nDesconhecidosTotal == 20);

    char *withCat = NULL;
    size_t withCatLen = 0u;
    assert(hubChecklistPatchJsonArray(orig20, pos,
                                      (1u << HUB_RES_STREAM) | (1u << HUB_RES_CATALOG),
                                      0, &withCat, &withCatLen) == 1);
    assert(strstr(withCat, "\"catalog\"") != NULL);
    assert(strstr(withCat, "\"u19\"") != NULL);
    assert(strstr(withCat, longTok) != NULL);

    char *roundTrip = NULL;
    size_t rtLen = 0u;
    assert(hubChecklistPatchJsonArray(withCat, withCatLen,
                                      (1u << HUB_RES_STREAM),
                                      0, &roundTrip, &rtLen) == 1);
    assert(rtLen == pos && !memcmp(roundTrip, orig20, pos));
    free(withCat);
    free(roundTrip);

    /* Malformed / non-array JSON must fail safely without producing output */
    char *badOut = (char *)0x1;
    size_t badLen = 99u;
    assert(hubChecklistPatchJsonArray("{\"not\":\"array\"}", 15u, 1u, 0, &badOut, &badLen) == 0);
    assert(badOut == NULL && badLen == 0u);
    assert(hubChecklistPatchJsonArray("[broken", 7u, 1u, 0, &badOut, &badLen) == 0);
    assert(badOut == NULL && badLen == 0u);
  }

  /* Media types checklist + unknown preservation */
  const char *origTypes = "[\"movie\",\"series\",\"channel\"]";
  assert(hubChecklistCarregarTiposJson(&ck, origTypes, strlen(origTypes)) == 1);
  assert(hubChecklistAlternarTipo(&ck, HUB_MTYPE_ANIME, 0) == HUB_CHECK_NAO_SUPORTADO);
  assert(hubChecklistAlternarTipo(&ck, HUB_MTYPE_SERIES, 0) == HUB_CHECK_ALTERADO);
  assert(hubChecklistAlternarTipo(&ck, HUB_MTYPE_MOVIE, 0) == HUB_CHECK_ULTIMO);
  n = hubChecklistSerializarTiposJson(&ck, outJson, sizeof outJson);
  assert(n > 0u && !strcmp(outJson, "[\"movie\",\"channel\"]"));

  /* P2-1: Contiguous category grouping prevents duplicate headers when raw JSON splits categories */
  {
    AioStatusCatalog *splitCat = (AioStatusCatalog *)calloc(1, sizeof *splitCat);
    assert(splitCat != NULL);
    const char *splitJson =
      "{\"data\":{\"presets\":["
        "{\"type\":\"a1\",\"name\":\"A1\",\"category\":\"Debrid\"},"
        "{\"type\":\"u1\",\"name\":\"U1\",\"category\":\"Usenet\"},"
        "{\"type\":\"a2\",\"name\":\"A2\",\"category\":\"Debrid\"}"
      "]}}";
    assert(aio_status_catalog(splitJson, splitCat) == 1 && splitCat->nPresets == 3);
    HubMpFiltro sf;
    hubMpFiltroReset(&sf);
    hubMpExtrairCategorias(&sf, splitCat);
    assert(hubMpFiltrar(&sf, splitCat) == 3);
    assert(hubMpIndiceReal(&sf, 0) == 0); /* A1 (Debrid) */
    assert(hubMpIndiceReal(&sf, 1) == 2); /* A2 (Debrid) grouped contiguously! */
    assert(hubMpIndiceReal(&sf, 2) == 1); /* U1 (Usenet) */
    free(splitCat);
  }

  /* Codex R3 P2-3: >24 distinct categories (30 presets in 30 categories) must NOT omit presets */
  {
    AioStatusCatalog *bigCat = (AioStatusCatalog *)calloc(1, sizeof *bigCat);
    assert(bigCat != NULL);
    bigCat->loaded = 1;
    bigCat->nPresets = 30;
    for (int i = 0; i < 30; i++) {
      snprintf(bigCat->presets[i].type, sizeof bigCat->presets[i].type, "preset_%02d", i + 1);
      snprintf(bigCat->presets[i].name, sizeof bigCat->presets[i].name, "Preset %02d", i + 1);
      snprintf(bigCat->presets[i].category, sizeof bigCat->presets[i].category, "Cat_%02d", i + 1);
    }
    HubMpFiltro bf;
    hubMpFiltroReset(&bf);
    hubMpExtrairCategorias(&bf, bigCat);
    assert(bf.nCategorias == HUB_MP_MAX_CATS);
    assert(bf.categoriaAtiva == 0); /* "Todos" */
    assert(hubMpFiltrar(&bf, bigCat) == 30);
    unsigned char seen[30];
    memset(seen, 0, sizeof seen);
    for (int v = 0; v < bf.nFiltrados; v++) {
      int ri = hubMpIndiceReal(&bf, v);
      assert(ri >= 0 && ri < 30);
      assert(seen[ri] == 0u); /* No duplicates */
      seen[ri] = 1u;
    }
    for (int i = 0; i < 30; i++) {
      assert(seen[i] == 1u); /* Zero presets omitted (30/30) */
    }

    /* Also verify overflow category contiguity + uncategorized tail (32 presets) */
    bigCat->nPresets = 32;
    snprintf(bigCat->presets[30].type, sizeof bigCat->presets[30].type, "preset_31");
    snprintf(bigCat->presets[30].name, sizeof bigCat->presets[30].name, "Preset 31");
    snprintf(bigCat->presets[30].category, sizeof bigCat->presets[30].category, "Cat_25");
    snprintf(bigCat->presets[31].type, sizeof bigCat->presets[31].type, "preset_32");
    snprintf(bigCat->presets[31].name, sizeof bigCat->presets[31].name, "Preset 32");
    bigCat->presets[31].category[0] = '\0';
    hubMpFiltroReset(&bf);
    hubMpExtrairCategorias(&bf, bigCat);
    assert(hubMpFiltrar(&bf, bigCat) == 32);
    int pos24 = -1, pos30 = -1;
    for (int v = 0; v < bf.nFiltrados; v++) {
      if (hubMpIndiceReal(&bf, v) == 24) pos24 = v;
      if (hubMpIndiceReal(&bf, v) == 30) pos30 = v;
    }
    assert(pos24 >= 0 && pos30 == pos24 + 1); /* Overflow Cat_25 grouped contiguously */
    assert(hubMpIndiceReal(&bf, 31) == 31);   /* Uncategorized emitted last */
    free(bigCat);
  }

  free(cat);
}

static void test_regras_marketplace(void) {
  AioStatusCatalog *cat = (AioStatusCatalog *)calloc(1, sizeof *cat);
  assert(cat != NULL);
  const char *json =
    "{\"data\":{\"presets\":["
      "{\"type\":\"torrentio\",\"name\":\"Torrentio\",\"category\":\"Debrid\",\"description\":\"Torrents\"},"
      "{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Debrid\",\"description\":\"Fast proxy\"},"
      "{\"type\":\"newznab\",\"name\":\"Newznab\",\"category\":\"Usenet\",\"description\":\"NZB indexer\"},"
      "{\"type\":\"cinemeta\",\"name\":\"Cinemeta\",\"category\":\"Catalogs\",\"description\":\"Metadata\"},"
      "{\"type\":\"opensubs\",\"name\":\"OpenSubtitles\",\"category\":\"Subtitles\",\"description\":\"Subs\"},"
      "{\"type\":\"blocked\",\"name\":\"Blocked One\",\"category\":\"Extras\",\"disabled\":true}"
    "]}}";
  assert(aio_status_catalog(json, cat) == 1 && cat->nPresets == 6);

  HubMpFiltro f;
  hubMpFiltroReset(&f);
  hubMpExtrairCategorias(&f, cat);
  /* 6 chips: Todos + Debrid + Usenet + Catalogs + Subtitles + Extras */
  assert(f.nCategorias == 6);
  assert(f.categorias[0].total == 6);
  assert(!strcmp(f.categorias[1].nome, "Debrid") && f.categorias[1].total == 2);

  /* 4-chip window indicators haAntes / haDepois (HM-07) */
  assert(f.chipInicio == 0 && f.haAntes == 0 && f.haDepois == 1);
  hubMpMoverChipFoco(&f, 4); /* focus chip 4 without applying category yet */
  assert(f.chipFocado == 4 && f.categoriaAtiva == 0);
  assert(f.chipInicio == 1 && f.haAntes == 1 && f.haDepois == 1);
  hubMpMoverChipFoco(&f, 1); /* focus chip 5 (last) */
  assert(f.chipInicio == 2 && f.haAntes == 1 && f.haDepois == 0);

  /* Select Debrid (chip 1), then search "COMET" (case-insensitive) keeping real index */
  f.chipFocado = 1;
  assert(hubMpAplicarChipFocado(&f, cat) == 2);
  assert(hubMpIndiceReal(&f, 0) == 0 && hubMpIndiceReal(&f, 1) == 1);
  assert(hubMpDefinirBusca(&f, cat, "cOmEt") == 1);
  assert(hubMpIndiceReal(&f, 0) == 1); /* real index in cat->presets */

  /* HM-03: empty search result then clear search preserves Debrid category */
  assert(hubMpDefinirBusca(&f, cat, "xyz") == 0 && f.focoVisivel == -1);
  assert(hubMpIndiceReal(&f, -1) == -1);
  assert(hubMpLimparBusca(&f, cat) == 2);
  assert(f.categoriaAtiva == 1); /* Debrid preserved! */

  /* Anti-duplication and disabled blocking (HM-06) */
  const char *draftTypes[] = {"torrentio"};
  assert(hubMpPodeAdicionar(&cat->presets[0], draftTypes, 1, 0) == HUB_MP_ADD_DUPLICADO);
  assert(hubMpPodeAdicionar(&cat->presets[1], draftTypes, 1, 0) == HUB_MP_ADD_OK);
  assert(hubMpPodeAdicionar(&cat->presets[1], draftTypes, 1, 1) == HUB_MP_ADD_SOMENTE_LEITURA);
  assert(hubMpPodeAdicionar(&cat->presets[5], draftTypes, 1, 0) == HUB_MP_ADD_DESABILITADO);

  /* P2-1: Contiguous category grouping prevents duplicate headers when raw JSON splits categories */
  {
    AioStatusCatalog *splitCat = (AioStatusCatalog *)calloc(1, sizeof *splitCat);
    assert(splitCat != NULL);
    const char *splitJson =
      "{\"data\":{\"presets\":["
        "{\"type\":\"a1\",\"name\":\"A1\",\"category\":\"Debrid\"},"
        "{\"type\":\"u1\",\"name\":\"U1\",\"category\":\"Usenet\"},"
        "{\"type\":\"a2\",\"name\":\"A2\",\"category\":\"Debrid\"}"
      "]}}";
    assert(aio_status_catalog(splitJson, splitCat) == 1 && splitCat->nPresets == 3);
    HubMpFiltro sf;
    hubMpFiltroReset(&sf);
    hubMpExtrairCategorias(&sf, splitCat);
    assert(hubMpFiltrar(&sf, splitCat) == 3);
    assert(hubMpIndiceReal(&sf, 0) == 0); /* A1 (Debrid) */
    assert(hubMpIndiceReal(&sf, 1) == 2); /* A2 (Debrid) grouped contiguously! */
    assert(hubMpIndiceReal(&sf, 2) == 1); /* U1 (Usenet) */
    free(splitCat);
  }

  /* Codex R3 P2-3: >24 distinct categories (30 presets in 30 categories) must NOT omit presets */
  {
    AioStatusCatalog *bigCat = (AioStatusCatalog *)calloc(1, sizeof *bigCat);
    assert(bigCat != NULL);
    bigCat->loaded = 1;
    bigCat->nPresets = 30;
    for (int i = 0; i < 30; i++) {
      snprintf(bigCat->presets[i].type, sizeof bigCat->presets[i].type, "preset_%02d", i + 1);
      snprintf(bigCat->presets[i].name, sizeof bigCat->presets[i].name, "Preset %02d", i + 1);
      snprintf(bigCat->presets[i].category, sizeof bigCat->presets[i].category, "Cat_%02d", i + 1);
    }
    HubMpFiltro bf;
    hubMpFiltroReset(&bf);
    hubMpExtrairCategorias(&bf, bigCat);
    assert(bf.nCategorias == HUB_MP_MAX_CATS);
    assert(bf.categoriaAtiva == 0); /* "Todos" */
    assert(hubMpFiltrar(&bf, bigCat) == 30);
    unsigned char seen[30];
    memset(seen, 0, sizeof seen);
    for (int v = 0; v < bf.nFiltrados; v++) {
      int ri = hubMpIndiceReal(&bf, v);
      assert(ri >= 0 && ri < 30);
      assert(seen[ri] == 0u); /* No duplicates */
      seen[ri] = 1u;
    }
    for (int i = 0; i < 30; i++) {
      assert(seen[i] == 1u); /* Zero presets omitted (30/30) */
    }

    /* Also verify overflow category contiguity + uncategorized tail (32 presets) */
    bigCat->nPresets = 32;
    snprintf(bigCat->presets[30].type, sizeof bigCat->presets[30].type, "preset_31");
    snprintf(bigCat->presets[30].name, sizeof bigCat->presets[30].name, "Preset 31");
    snprintf(bigCat->presets[30].category, sizeof bigCat->presets[30].category, "Cat_25");
    snprintf(bigCat->presets[31].type, sizeof bigCat->presets[31].type, "preset_32");
    snprintf(bigCat->presets[31].name, sizeof bigCat->presets[31].name, "Preset 32");
    bigCat->presets[31].category[0] = '\0';
    hubMpFiltroReset(&bf);
    hubMpExtrairCategorias(&bf, bigCat);
    assert(hubMpFiltrar(&bf, bigCat) == 32);
    int pos24 = -1, pos30 = -1;
    for (int v = 0; v < bf.nFiltrados; v++) {
      if (hubMpIndiceReal(&bf, v) == 24) pos24 = v;
      if (hubMpIndiceReal(&bf, v) == 30) pos30 = v;
    }
    assert(pos24 >= 0 && pos30 == pos24 + 1); /* Overflow Cat_25 grouped contiguously */
    assert(hubMpIndiceReal(&bf, 31) == 31);   /* Uncategorized emitted last */
    free(bigCat);
  }

  free(cat);
}

static void test_regras_picker(void) {
  AioPresetOption opt;
  memset(&opt, 0, sizeof opt);
  opt.required = 1;
  opt.hasMax = 1;
  opt.maxVal = 2.0;
  opt.nChoices = 12;
  for (int i = 0; i < 12; i++) {
    snprintf(opt.choices[i], sizeof opt.choices[0], "opt_%d", i);
    snprintf(opt.choiceLabels[i], sizeof opt.choiceLabels[0], "Option %d", i);
  }
  assert(hubPickerPrecisaLista(&opt, 0) == 1); /* >10 opens radio list */

  /* Multi-select HS-02..04: local copy, maxVal, required, cancel */
  HubPickerEstado pk;
  const char *init[] = {"opt_1", "opt_5"};
  hubPickerIniciar(&pk, &opt, 1, init, 2);
  assert(hubPickerSelecionadosRascunho(&pk) == 2 && !hubPickerSujo(&pk));
  assert(pk.foco == 1 && !strcmp(pk.focoId, "opt_1"));

  /* HS-03: maxVal=2 blocks adding 3rd, allows unchecking existing */
  assert(hubPickerAlternar(&pk, 3, 0) == HUB_PICK_LIMITE_MAX);
  assert(hubPickerAlternar(&pk, 5, 0) == HUB_PICK_OK);
  assert(hubPickerSelecionadosRascunho(&pk) == 1 && hubPickerSujo(&pk));
  assert(hubPickerAlternar(&pk, 3, 0) == HUB_PICK_OK);
  assert(hubPickerSelecionadosRascunho(&pk) == 2);

  /* HS-04: clearing all on required field blocks Concluir */
  assert(hubPickerLimpar(&pk, 0) == HUB_PICK_OK);
  assert(hubPickerPodeConcluir(&pk) == HUB_PICK_OBRIGATORIO);
  assert(hubPickerConfirmar(&pk, 0) == HUB_PICK_OBRIGATORIO);

  /* Cancel restores original copy completely */
  hubPickerCancelar(&pk);
  assert(!hubPickerSujo(&pk) && hubPickerSelecionadosRascunho(&pk) == 2);

  /* Stable-ID focus restoration + empty list safety */
  assert(hubPickerRestaurarFoco(&pk, "opt_9", 0) == 9);
  assert(hubPickerRestaurarFoco(&pk, "missing", 99) == 11);
  assert(hubRestaurarFocoPorId(NULL, 0, "x", 3) == -1);
}

static void test_regras_nntp(void) {
  /* Validation: host, port 0/1/65535/65536, connections 0/1/50/51 */
  assert(!hubNntpValidarHost("") && !hubNntpValidarHost("bad host") && !hubNntpValidarHost("a/b"));
  assert(hubNntpValidarHost("news.provider.example"));
  assert(!hubNntpValidarPorta(0) && !hubNntpValidarPorta(-1));
  assert(hubNntpValidarPorta(1) && hubNntpValidarPorta(65535));
  assert(!hubNntpValidarPorta(65536));
  assert(!hubNntpValidarConexoes(0) && hubNntpValidarConexoes(1) &&
         hubNntpValidarConexoes(50) && !hubNntpValidarConexoes(51));

  HubNntpLista l;
  hubNntpListaIniciar(&l);
  HubNntpServidor s1, s2;
  hubNntpPadrao(&s1);
  snprintf(s1.host, sizeof s1.host, "news1.example.com");
  snprintf(s1.password, sizeof s1.password, "TOP_" "SECRET_NNTP_PW");
  s1.port = 0;
  assert(hubNntpListaAdicionar(&l, &s1, 0) == HUB_NNTP_ERR_PORTA);
  s1.port = 65536;
  assert(hubNntpListaAdicionar(&l, &s1, 0) == HUB_NNTP_ERR_PORTA);
  s1.port = 563;
  assert(hubNntpListaAdicionar(&l, &s1, 1) == HUB_NNTP_ERR_SOMENTE_LEITURA);
  assert(hubNntpListaAdicionar(&l, &s1, 0) == HUB_NNTP_OK);

  /* Password masking & safe summary never leak secret */
  char mask[32], summary[160];
  hubNntpMascararSenha(s1.password, mask, sizeof mask);
  assert(!strcmp(mask, HUB_NNTP_MASK) && !strstr(mask, "TOP_SECRET"));
  hubNntpResumoSeguro(&s1, summary, sizeof summary);
  assert(strstr(summary, "news1.example.com:563") != NULL && !strstr(summary, "TOP_SECRET"));

  /* URI parser & formatter (Codex P2-1: preserves /connections in URI round-trip) */
  char credUri[256];
  nntpCredUri(credUri, sizeof credUri, "user1", "pw123", "news2.example.com:563");
  assert(hubNntpParseUri(credUri, &s2) == 1);
  assert(s2.ssl == 1 && s2.port == 563 && s2.maxConnections == 10 && !strcmp(s2.host, "news2.example.com"));
  nntpCredUri(credUri, sizeof credUri, "user1", "pw123", "news2.example.com:563/30");
  assert(hubNntpParseUri(credUri, &s2) == 1);
  assert(s2.ssl == 1 && s2.port == 563 && s2.maxConnections == 30 && !strcmp(s2.host, "news2.example.com"));
  {
    char uriOut[256];
    assert(hubNntpFormatarUri(&s2, uriOut, sizeof uriOut) == 1);
    assert(!strcmp(uriOut, credUri));
    HubNntpServidor rt;
    assert(hubNntpParseUri(uriOut, &rt) == 1 && rt.maxConnections == 30 && rt.port == 563 && rt.ssl == 1);
    hubNntpLimparServidor(&rt);
    hubWipeMem(uriOut, sizeof uriOut);
  }

  /* Codex R3 P2-1: RFC-3986 percent-encoding of user/pass + bracketed IPv6 with or without port */
  {
    HubNntpServidor sp, rt;
    char uriOut[512];
    hubNntpPadrao(&sp);
    snprintf(sp.host, sizeof sp.host, "news.special.example");
    sp.port = 563;
    sp.ssl = 1;
    sp.maxConnections = 30;
    snprintf(sp.username, sizeof sp.username, "usr/1@: ?#%%");
    snprintf(sp.password, sizeof sp.password, "has/" "slash@: ?#%%");
    assert(hubNntpFormatarUri(&sp, uriOut, sizeof uriOut) == 1);
    /* Must NOT contain raw '/' inside authority (the only '/' after "://" must be "/30"). */
    const char *afterScheme = strstr(uriOut, "://");
    assert(afterScheme != NULL);
    const char *firstSlash = strchr(afterScheme + 3, '/');
    assert(firstSlash != NULL && !strcmp(firstSlash, "/30"));
    assert(strstr(uriOut, "has/" "slash") == NULL);
    assert(hubNntpParseUri(uriOut, &rt) == 1);
    assert(!strcmp(rt.username, "usr/1@: ?#%"));
    assert(!strcmp(rt.password, "has/" "slash@: ?#%"));
    assert(!strcmp(rt.host, "news.special.example"));
    assert(rt.port == 563 && rt.ssl == 1 && rt.maxConnections == 30);
    hubNntpLimparServidor(&sp);
    hubNntpLimparServidor(&rt);
    hubWipeMem(uriOut, sizeof uriOut);

    /* IPv6 bracketed without port + percent-encoded slash in password + /30 */
    nntpCredUri(credUri, sizeof credUri, "user", "has%2Fslash", "[2001:db8::1]/30");
    assert(hubNntpParseUri(credUri, &rt) == 1);
    assert(rt.ssl == 1 && rt.port == 563 && rt.maxConnections == 30);
    assert(!strcmp(rt.host, "2001:db8::1"));
    assert(!strcmp(rt.username, "user") && !strcmp(rt.password, "has/" "slash"));
    assert(hubNntpFormatarUri(&rt, uriOut, sizeof uriOut) == 1);
    nntpCredUri(credUri, sizeof credUri, "user", "has%2Fslash", "[2001:db8::1]:563/30");
    assert(!strcmp(uriOut, credUri));
    hubNntpLimparServidor(&sp);
    assert(hubNntpParseUri(uriOut, &sp) == 1);
    assert(!strcmp(sp.host, "2001:db8::1") && sp.port == 563 && sp.ssl == 1 && sp.maxConnections == 30);
    assert(!strcmp(sp.username, "user") && !strcmp(sp.password, "has/" "slash"));
    hubNntpLimparServidor(&sp);
    hubNntpLimparServidor(&rt);
    hubWipeMem(uriOut, sizeof uriOut);

    /* IPv6 bracketed bare without credentials, port, or connections */
    assert(hubNntpParseUri("nntps://[2001:db8::1]", &rt) == 1);
    assert(rt.ssl == 1 && rt.port == 563 && rt.maxConnections == 10);
    assert(!strcmp(rt.host, "2001:db8::1") && rt.username[0] == '\0' && rt.password[0] == '\0');
    assert(hubNntpFormatarUri(&rt, uriOut, sizeof uriOut) == 1);
    assert(!strcmp(uriOut, "nntps://[2001:db8::1]:563/10"));
    assert(hubNntpParseUri(uriOut, &sp) == 1);
    assert(!strcmp(sp.host, "2001:db8::1") && sp.port == 563 && sp.ssl == 1 && sp.maxConnections == 10);
    hubNntpLimparServidor(&sp);
    hubNntpLimparServidor(&rt);
    hubWipeMem(uriOut, sizeof uriOut);

    /* Plain nntp:// IPv6 without port uses default 119; explicit port also accepted */
    assert(hubNntpParseUri("nntp://[2001:db8::1]", &rt) == 1);
    assert(rt.ssl == 0 && rt.port == 119 && rt.maxConnections == 10 && !strcmp(rt.host, "2001:db8::1"));
    assert(hubNntpParseUri("nntps://[2001:db8::1]:563", &rt) == 1);
    assert(rt.ssl == 1 && rt.port == 563 && rt.maxConnections == 10 && !strcmp(rt.host, "2001:db8::1"));
    assert(hubNntpParseUri("nntps://[2001:db8::1]:563/25", &rt) == 1);
    assert(rt.ssl == 1 && rt.port == 563 && rt.maxConnections == 25 && !strcmp(rt.host, "2001:db8::1"));

    /* Malformed percent sequences preserved literally without UB/overflow */
    char malformedPass[] = {'b', 'a', 'd', '%', 'Z', 'Z', '%', '\0'};
    nntpCredUri(credUri, sizeof credUri, "u%2", malformedPass, "[2001:db8::1]");
    assert(hubNntpParseUri(credUri, &rt) == 1);
    assert(!strcmp(rt.username, "u%2") && !strcmp(rt.password, malformedPass));
    hubNntpLimparServidor(&rt);

    /* Malformed IPv6 / bracket forms rejected cleanly */
    assert(!hubNntpParseUri("nntps://[2001:db8::1", &rt));
    assert(!hubNntpParseUri("nntps://[]", &rt));
    assert(!hubNntpParseUri("nntps://[2001:db8::1]:", &rt));
    assert(!hubNntpParseUri("nntps://[2001:db8::1]junk", &rt));
    assert(!hubNntpParseUri("nntps://2001:db8::1", &rt));
  }
  nntpCredUri(credUri, sizeof credUri, "user1", "pw123", "news2.example.com:563/99");
  assert(!hubNntpParseUri(credUri, &s2));
  assert(!hubNntpParseUri("nntp://bad.example.com:65536", &s2));
  nntpCredUri(credUri, sizeof credUri, "user1", "pw123", "news2.example.com:563");
  assert(hubNntpParseUri(credUri, &s2) == 1);
  assert(hubNntpListaAdicionar(&l, &s2, 0) == HUB_NNTP_OK && l.count == 2);

  /* Reorder CH+/CH- clamped without losing ID */
  uint32_t id2 = l.itens[1].id;
  assert(hubNntpListaReordenar(&l, 0, -1, 0) == 0); /* already top */
  assert(hubNntpListaReordenar(&l, 1, +1, 0) == 1); /* already bottom */
  assert(hubNntpListaReordenar(&l, 1, -1, 0) == 0); /* moves up */
  assert(l.itens[0].id == id2 && l.foco == 0);

  /* 2-step deletion confirmation + cancel + undo */
  assert(hubNntpConfirmarRemocao(&l, 0, 0) == 0); /* 1st OK arms */
  assert(l.count == 2 && l.confirmarRemId == id2);
  hubNntpCancelarRemocao(&l);
  assert(l.confirmarRemId == 0u);
  assert(hubNntpConfirmarRemocao(&l, 0, 0) == 0); /* arm again */
  assert(hubNntpConfirmarRemocao(&l, 0, 0) == 1); /* 2nd OK deletes */
  assert(l.count == 1 && l.itens[0].id != id2);
  assert(hubNntpDesfazerRemocao(&l, 0) == 1 && l.count == 2 && l.itens[0].id == id2);

  hubNntpListaLimpar(&l);
  hubNntpLimparServidor(&s1);
  hubNntpLimparServidor(&s2);
  assert(s1.password[0] == '\0' && l.count == 0 && l.foco == -1);
}

static void test_regras_template_collector(void) {
  const char *atual =
    "{\"apiKey\":\"USER_" "SECRET_KEY\",\"resultLimits\":{\"global\":5,\"service\":4},"
    "\"preferredLanguages\":[\"pt\"]}";
  const char *anterior =
    "{\"resultLimits\":{\"global\":5,\"service\":2},\"preferredLanguages\":[\"en\"]}";
  const char *templ =
    "{\"apiKey\":\"TMPL_" "SECRET_KEY\",\"resultLimits\":{\"global\":10,\"service\":8,\"indexer\":3},"
    "\"preferredLanguages\":[\"es\"],\"hideErrors\":false}";

  char cand[1024];
  size_t candLen = 0u;
  HubTemplatePrevia *prev = (HubTemplatePrevia *)calloc(1, sizeof *prev);
  assert(prev != NULL);

  assert(hubTemplatePreparar(atual, strlen(atual), anterior, strlen(anterior),
                             templ, strlen(templ), prev, cand, sizeof cand, &candLen) == AIOJSON_OK);
  assert(prev->report.adicionados == 2u); /* resultLimits.indexer + hideErrors */
  assert(prev->report.atualizados == 1u); /* resultLimits.global */
  assert(prev->report.conflitos == 2u);   /* resultLimits.service + preferredLanguages */
  assert(prev->report.bloqueados == 1u);  /* apiKey */
  assert(prev->somenteBloqueados == 0);
  assert(hubTemplateMudancasEfetivas(prev) == 3u);

  /* Secret value is masked in preview items and never leaked */
  int sawApiKey = 0;
  for (int i = 0; i < prev->nItens; i++) {
    assert(!strstr(prev->itens[i].antes, "USER_" "SECRET_KEY"));
    assert(!strstr(prev->itens[i].depois, "TMPL_" "SECRET_KEY"));
    if (!strcmp(prev->itens[i].path, "apiKey")) {
      sawApiKey = 1;
      assert(prev->itens[i].tipo == HUB_TMPL_ITEM_BLOQUEADO);
      assert(!strcmp(prev->itens[i].antes, HUB_NNTP_MASK));
      assert(!strcmp(prev->itens[i].depois, HUB_NNTP_MASK));
    }
  }
  assert(sawApiKey == 1);

  /* Cannot override a blocked field; can resolve conflict path to template */
  assert(!hubTemplateDefinirResolucao(prev, "apiKey", HUB_TMPL_RES_USAR_TEMPLATE));
  assert(hubTemplateDefinirResolucao(prev, "resultLimits.service", HUB_TMPL_RES_USAR_TEMPLATE));
  size_t usarTmpl = 0u;
  assert(hubTemplateContarConflitos(prev, &usarTmpl) == 2u && usarTmpl == 1u);
  assert(hubTemplateMudancasEfetivas(prev) == 4u);

  char rebuilt[1024];
  size_t rebLen = 0u;
  assert(hubTemplateReconstruirCandidato(prev, atual, strlen(atual), anterior, strlen(anterior),
                                         templ, strlen(templ), rebuilt, sizeof rebuilt, &rebLen) == AIOJSON_OK);
  assert(strstr(rebuilt, "\"service\":8") != NULL);
  assert(strstr(rebuilt, "\"preferredLanguages\":[\"pt\"]") != NULL); /* kept mine */
  assert(strstr(rebuilt, "\"apiKey\":\"USER_" "SECRET_KEY\"") != NULL); /* protected kept */
  assert(strstr(rebuilt, "\"hideErrors\":false") != NULL);

  /* Protected-only template (HT-03) and invalid JSON leave original/guard intact */
  char guard[64] = "INTACT";
  const char *blockedTmpl = "{\"apiKey\":\"BAD\",\"services\":[]}";
  assert(hubTemplatePreparar(atual, strlen(atual), NULL, 0u,
                             blockedTmpl, strlen(blockedTmpl),
                             prev, cand, sizeof cand, &candLen) == AIOJSON_OK);
  assert(prev->somenteBloqueados == 1 && prev->report.bloqueados == 2u);
  assert(!strcmp(cand, atual));

  const char *brokenTmpl = "{broken";
  assert(hubTemplatePreparar(atual, strlen(atual), NULL, 0u, brokenTmpl, strlen(brokenTmpl),
                             prev, guard, sizeof guard, &candLen) == AIOJSON_ERR_SYNTAX);
  assert(!strcmp(guard, "INTACT") && candLen == 0u);

  free(prev);
}

static void test_usenet_health_idempotente(void) {
  AioHealthResult *hr = (AioHealthResult *)calloc(1, sizeof *hr);
  assert(hr != NULL);
  const char *healthJson =
    "{\"success\":true,\"data\":{\"results\":["
      "{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":40,\"ok\":true}"
    "]}}";
  assert(aio_parse_health_test(healthJson, hr) == 1);
  assert(hr->count == 1 && hr->passed == 1 && hr->failed == 0);

  AioUsenetDiag dWarn;
  assert(aio_diagnose_usenet(
    "{\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &dWarn) == 1);
  assert(dWarn.status == AIO_USENET_NO_BRIDGE);

  /* Call twice -> strictly idempotent (never double-adds item or failed count) */
  aio_health_append_usenet_diag(hr, &dWarn);
  assert(hr->count == 2 && hr->passed == 1 && hr->failed == 1);
  aio_health_append_usenet_diag(hr, &dWarn);
  assert(hr->count == 2 && hr->passed == 1 && hr->failed == 1);
  /* Self-aliasing call &hr->usenet must also stay intact and idempotent */
  aio_health_append_usenet_diag(hr, &hr->usenet);
  assert(hr->count == 2 && hr->passed == 1 && hr->failed == 1 && hr->usenet.status == AIO_USENET_NO_BRIDGE);

  /* Flip from warning -> BRIDGE_OK updates in place cleanly */
  AioUsenetDiag dOk;
  assert(aio_diagnose_usenet(
    "{\"services\":[{\"id\":\"nzbdav\",\"enabled\":true,"
    "\"credentials\":{\"url\":\"https://dav.example.net\",\"apiKey\":\"K1\"}}],"
    "\"presets\":[{\"type\":\"newznab\",\"enabled\":true}]}", &dOk) == 1);
  aio_health_append_usenet_diag(hr, &dOk);
  assert(hr->count == 2 && hr->passed == 2 && hr->failed == 0 && hr->items[1].ok == 1);

  /* Flip to NONE removes Usenet (TV) row cleanly */
  AioUsenetDiag dNone = {0};
  aio_health_append_usenet_diag(hr, &dNone);
  assert(hr->count == 1 && hr->passed == 1 && hr->failed == 0 && hr->usenet.status == AIO_USENET_NONE);

  free(hr);
}

static void test_aiopair_contratos(void) {
  aiopair_close();
  uint32_t g0 = aiopair_generation();
  assert(aiopair_remaining_s(0u) == 0);

  /* 1. Start session, wait for WAITING, verify generation++ & remaining_s with wraparound */
  atomic_store(&gPairMode, PAIR_MODE_HOLD_THEN_EXPIRE);
  atomic_store(&gPairHoldRelease, 0);
  atomic_store(&gPairWaitingHit, 0);
  atomic_store(&gPairClosedCount, 0);
  assert(aiopair_start("https://instance.invalid") == 1);
  uint32_t g1 = aiopair_generation();
  assert(g1 > g0);

  while (!atomic_load(&gPairWaitingHit)) {
    /* Wait until worker reaches WAITING and invokes take */
  }
  char url[512] = {0};
  assert(aiopair_state(url, sizeof url) == AIOPAIR_WAITING && url[0] != '\0');

  /* Wraparound-safe countdown across UINT32_MAX */
  uint32_t anchor = UINT32_MAX - 999u;
  int rem0 = aiopair_remaining_s(anchor);
  assert(rem0 >= 295 && rem0 <= 300);
  int rem10 = aiopair_remaining_s(anchor + 10000u);
  assert(rem10 == rem0 - 10);
  int remDone = aiopair_remaining_s(anchor + 305000u);
  assert(remDone == 0);

  /* Release worker to receive HTTP 410 (EXPIRED) and wait for close */
  atomic_store(&gPairHoldRelease, 1);
  while (atomic_load(&gPairClosedCount) == 0) {
    /* Wait for worker thread cleanup before next case */
  }
  assert(aiopair_state(url, sizeof url) == AIOPAIR_EXPIRED && url[0] == '\0');
  assert(aiopair_remaining_s(anchor + 1000u) == 0);

  /* 2. MISSING_NONCE must be rejected without calling instance /api/v1/user */
  atomic_store(&gPairMode, PAIR_MODE_MISSING_NONCE);
  atomic_store(&gPairInstanceCalls, 0);
  atomic_store(&gPairClosedCount, 0);
  assert(aiopair_start("https://instance.invalid") == 1);
  uint32_t g2 = aiopair_generation();
  assert(g2 > g1);
  while (atomic_load(&gPairClosedCount) == 0) {
    /* Wait for MISSING_NONCE rejection and close */
  }
  char auth[512] = {0}, orig[256] = {0};
  assert(atomic_load(&gPairInstanceCalls) == 0);
  assert(aiopair_state(url, sizeof url) == AIOPAIR_ERROR && url[0] == '\0');
  assert(aiopair_take(auth, sizeof auth, orig, sizeof orig) == 0);

  /* 3. Valid nonce + origin succeeds, consumes once, and close bumps generation */
  atomic_store(&gPairMode, PAIR_MODE_GOOD);
  atomic_store(&gPairInstanceCalls, 0);
  assert(aiopair_start("https://instance.invalid") == 1);
  uint32_t g3 = aiopair_generation();
  assert(g3 > g2);
  while (aiopair_state(NULL, 0u) != AIOPAIR_SYNCED) {
    /* Wait for sync completion */
  }
  assert(atomic_load(&gPairInstanceCalls) == 1);
  assert(aiopair_remaining_s(1000u) == 0);
  assert(aiopair_take(auth, sizeof auth, orig, sizeof orig) == 1);
  assert(!strcmp(orig, "https://instance.invalid"));
  assert(aiopair_take(auth, sizeof auth, orig, sizeof orig) == 0);
  hubWipeMem(auth, sizeof auth);

  aiopair_close();
  assert(aiopair_generation() > g3);
  assert(aiopair_remaining_s(2000u) == 0);
  /* Allow detached worker thread to finish free(p) before LSan exit check. */
  clock_t settleStart = clock();
  while (settleStart != (clock_t)-1 && (clock() - settleStart) < (CLOCKS_PER_SEC / 20)) {
    /* brief C11 settle */
  }
}

int main(void) {
  test_hub_referencia_contratos();
  test_mov_primitivas_e_curvas();
  test_mv01_throttle();
  test_mv03_toggle_e_tremor();
  test_mv04_chip_strip_e_debounce();
  test_mv05_pergunta();
  test_mv06_health();
  test_mv07_pair();
  test_mv08_toast();
  test_mv09_skeleton_e_mv10_wizard();
  test_regras_checklist_e_parser_status();
  test_regras_marketplace();
  test_regras_picker();
  test_regras_nntp();
  test_regras_template_collector();
  test_usenet_health_idempotente();
  test_aiopair_contratos();
  puts("hub_aiostreams_contratos: all contracts passed (MV-01..10, HR/HM/HS/HT, aiostreams, aiopair)");
  return 0;
}
