/* Focused unit/regression coverage for P2A (#1075) and P2B (#24, #29) engine
 * internals: ANC_MAX anchor_add eviction/ordering, DonorEnv dc_join/dc_free
 * overlap/trim/cap, #30 match_to_fill(), mt_fine cancel/stop/relieve, and
 * #29 follow_end_check + fill_next event 6 (disjoint from edit-map event 5). */
#include "../src/dts/dts_engine.c"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static MatchSide make_side(double t0_s, int n_samples, float base_val) {
  MatchSide s;
  memset(&s, 0, sizeof s);
  s.t0_ns = (int64_t)llround(t0_s * 1e9);
  s.cap = n_samples;
  s.ev.n = n_samples;
  s.ev.max = n_samples;
  for (int b = 0; b < DTS_MATCH_BANDS; b++) {
    s.env[b] = av_malloc(sizeof(float) * (size_t)n_samples);
    assert(s.env[b]);
    s.ev.env[b] = s.env[b];
    for (int i = 0; i < n_samples; i++)
      s.env[b][i] = base_val + (float)(b * 1000) + (float)i * 0.01f;
  }
  return s;
}

static void test_anc_max(void) {
  DtsEngine *e = dts_engine_create();
  assert(e);
  /* Ignored when not another cut (|ext_cut_s| <= 10). */
  e->ext_cut_s = 5;
  anchor_add(e, 100.0, 1.0);
  assert(e->anc_n == 0);
  /* Another cut (-2998 s): insert out of order, test <20 s near-duplicate update. */
  e->ext_cut_s = -2998;
  anchor_add(e, 500.0, 50.0);
  anchor_add(e, 100.0, 10.0);
  anchor_add(e, 110.0, 12.5);   /* within 20 s of 100.0 -> replaces in place */
  assert(e->anc_n == 2);
  assert(fabs(e->anc_t[0] - 110.0) < 1e-6 && fabs(e->anc_o[0] - 12.5) < 1e-6);
  assert(fabs(e->anc_t[1] - 500.0) < 1e-6 && fabs(e->anc_o[1] - 50.0) < 1e-6);
  /* Fill beyond ANC_MAX (32): insert 40 well-spaced points + one tight pair. */
  e->anc_n = 0;
  for (int i = 0; i < ANC_MAX; i++) anchor_add(e, (double)(i * 100), (double)(i * 5));
  assert(e->anc_n == ANC_MAX);
  /* Add a point only 25 s after anchor 10 (1000.0) -> tightest pair gets evicted on overflow. */
  anchor_add(e, 1025.0, 51.0);
  assert(e->anc_n == ANC_MAX);
  /* Add 8 more far points and verify strict ascending order and ANC_MAX cap. */
  for (int i = 0; i < 8; i++) anchor_add(e, 5000.0 + (double)(i * 200), 250.0 + (double)(i * 10));
  assert(e->anc_n == ANC_MAX);
  assert(fabs(e->anc_t[0] - 0.0) < 1e-6);     /* first anchor never dropped */
  for (int i = 1; i < e->anc_n; i++) assert(e->anc_t[i] > e->anc_t[i - 1]);
  /* Non-finite values ignored. */
  int n_before = e->anc_n;
  anchor_add(e, NAN, 1.0);
  anchor_add(e, 9999.0, INFINITY);
  assert(e->anc_n == n_before);
  dts_engine_destroy(e);
  puts("ok    ANC_MAX anchor_add sorting, near-dedup and eviction");
}

static void test_donor_env(void) {
  const int hz = DTS_MATCH_HZ;
  /* 1) First creation from a 10 s side at t0 = 100 s. */
  MatchSide s1 = make_side(100.0, 10 * hz, 1.0f);
  DonorEnv *d1 = dc_join(NULL, &s1, 100.0, 1.0);
  assert(d1 && d1->n == 10 * hz && fabs(d1->t0 - 100.0) < 1e-6 && fabs(d1->k - 1.0) < 1e-9);
  assert(fabsf(d1->env[0][0] - 1.0f) < 1e-6f);
  match_side_free(&s1);

  /* 2) Append overlapping side [108 s .. 120 s] with keep_from = 102 s:
   * drops first 2 s of d1, keeps d1 settled values in [108..110 s], appends [110..120 s]. */
  MatchSide s2 = make_side(108.0, 12 * hz, 50.0f);
  DonorEnv *d2 = dc_join(d1, &s2, 102.0, 1.0);
  assert(d2 && fabs(d2->t0 - 102.0) < 1e-6 && d2->n == 18 * hz);
  /* At t = 109 s (index 7*hz in d2): must keep d1 value (1.0 + 9*hz*0.01), NOT s2 (50.0 + ...). */
  assert(fabsf(d2->env[0][7 * hz] - d1->env[0][9 * hz]) < 1e-6f);
  /* At t = 111 s (index 9*hz in d2): must come from s2 (index 3*hz in s2). */
  assert(fabsf(d2->env[0][9 * hz] - s2.ev.env[0][3 * hz]) < 1e-6f);
  match_side_free(&s2);
  dc_free(d1);

  /* 3) Gap or overlap < 0.5 s returns NULL without leaking. */
  MatchSide gap = make_side(125.0, 5 * hz, 2.0f);
  assert(dc_join(d2, &gap, 102.0, 1.0) == NULL);
  match_side_free(&gap);
  MatchSide short_ov = make_side(119.8, 5 * hz, 2.0f);   /* 0.2 s overlap < 0.5 s */
  assert(dc_join(d2, &short_ov, 102.0, 1.0) == NULL);
  match_side_free(&short_ov);

  /* 4) Cap at DC_MAX_S * hz trims oldest samples cleanly. */
  MatchSide big = make_side(118.0, (DC_MAX_S + 10) * hz, 7.0f);
  DonorEnv *d3 = dc_join(d2, &big, 102.0, 1.0);
  assert(d3 && d3->n == DC_MAX_S * hz);
  assert(d3->t0 > d2->t0);
  match_side_free(&big);
  dc_free(d2);
  dc_free(d3);
  puts("ok    DonorEnv dc_join overlap preservation, trimming, gap reject and DC_MAX_S cap");
}

static void test_match_to_fill_and_mt_fine(void) {
  DtsEngine *e = dts_engine_create();
  assert(e);
  /* 1) Guards: mt_check, mt_fine, !mt_auto, already no_donor leave mc untouched. */
  struct MatchCap *mc = calloc(1, sizeof *mc);
  assert(mc);
  mc->main_stream = 1; mc->donor_stream = 2; mc->alt_stream = 3;
  mc->s[0].ev.max = 100;   /* capture still filling on this file's side */
  mc->s[2] = make_side(10.0, 2 * DTS_MATCH_HZ, 1.0f);
  e->mt = mc;

  e->mt_auto = 0; e->mt_check = 0; e->mt_fine = 0;
  match_to_fill(e);
  assert(!mc->no_donor && !e->mt_quick && mc->alt_stream == 3);

  e->mt_auto = 1; e->mt_check = 1;
  match_to_fill(e);
  assert(!mc->no_donor && !e->mt_quick && mc->alt_stream == 3);

  e->mt_check = 0; e->mt_fine = 1;
  match_to_fill(e);
  assert(!mc->no_donor && !e->mt_quick && mc->alt_stream == 3);

  /* 2) Active automatic capture in progress converts cleanly to missing-scene capture. */
  e->mt_fine = 0; e->mt_auto = 1;
  match_to_fill(e);
  assert(mc->no_donor == 1 && e->mt_quick == 1 && mc->alt_stream == -1 && mc->s[2].env[0] == NULL);

  /* Calling again when already no_donor is a no-op. */
  match_to_fill(e);
  assert(mc->no_donor == 1 && e->mt_quick == 1);

  /* 3) #24 dts_engine_external_match_stop stops capture cleanly, nothing reported. */
  e->mt_state = 1; e->mt_ncand = 2; e->fw_autoarm = 1;
  dts_engine_external_match_stop(e);
  assert(e->mt == NULL && e->mj == NULL && e->mt_state == 0 && e->mt_ncand == 0);
  assert(e->mt_auto == 0 && e->mt_quick == 0 && e->fw_autoarm == 0 && e->mt_fine == 0 && e->mt_fine_again == 0);
  { DtsMatchInfo mi; assert(dts_engine_external_match_poll(e, &mi) == 0); }

  /* 4) mt_fine + match_cancel (jump during refine): schedules mt_fine_again while mt_retry < 3. */
  e->mt = calloc(1, sizeof *e->mt); assert(e->mt);
  e->mt_auto = 1; e->mt_fine = 1; e->mt_retry = 0; e->mt_state = 1;
  match_cancel(e);
  assert(e->mt == NULL && e->mt_fine == 0 && e->mt_fine_again == 1 && e->mt_retry == 1 && e->fw_autoarm == 1 && e->mt_state == 0);

  /* mt_retry == 3: does not schedule mt_fine_again again. */
  e->mt = calloc(1, sizeof *e->mt); assert(e->mt);
  e->mt_auto = 1; e->mt_fine = 1; e->mt_retry = 3; e->fw_autoarm = 0; e->mt_fine_again = 0;
  match_cancel(e);
  assert(e->mt == NULL && e->mt_fine == 0 && e->mt_fine_again == 0 && e->fw_autoarm == 0);

  /* 5) dts_engine_external_match_stop clears pending mt_fine_again too. */
  e->mt_fine_again = 1;
  dts_engine_external_match_stop(e);
  assert(e->mt_fine_again == 0);

  /* 6) dts_engine_external_relieve stops active mt_fine capture and sets 30 s relief_until. */
  DtsEngine donor_stub;
  memset(&donor_stub, 0, sizeof donor_stub);
  e->ext = &donor_stub;
  e->mt = calloc(1, sizeof *e->mt); assert(e->mt);
  e->mt_fine = 1; e->mt_fine_again = 1; e->mt_state = 1; e->mt_auto = 1;
  assert(dts_engine_external_relieve(e) == 1);
  assert(e->mt == NULL && e->mt_fine == 0 && e->mt_fine_again == 0 && e->mt_state == 0 && e->relief_until > 0);
  /* Nothing left active and not in FW_FILL -> returns 0. */
  assert(dts_engine_external_relieve(e) == 0);
  e->ext = NULL;

  dts_engine_destroy(e);
  puts("ok    #30 match_to_fill, mt_fine cancel/stop/relieve and #24 match_stop");
}

static void test_follow_end_check_event6(void) {
  DtsEngine *e = dts_engine_create();
  assert(e);
  DtsEngine donor_stub;
  AVFormatContext fmt_stub;
  struct Follow fw_stub;
  memset(&donor_stub, 0, sizeof donor_stub);
  memset(&fmt_stub, 0, sizeof fmt_stub);
  memset(&fw_stub, 0, sizeof fw_stub);
  fmt_stub.duration = 500LL * AV_TIME_BASE;   /* donor is 500 s long */
  donor_stub.fmt = &fmt_stub;
  e->ext = &donor_stub;
  e->fw = &fw_stub;
  e->fw_state = FW_FILL;
  e->ext_offset_ns = 270000LL * 1000000LL;    /* +270 s offset */
  e->ext_base_ns = 0;

  /* Before donor end (now=760 -> donor at=490 < 499): fill_past stays 0. */
  follow_end_check(e, 760.0);
  assert(!e->fill_past && !e->fill_end);

  /* Past donor end (now=769.5 -> donor at=499.5 >= 499): fill_past becomes 1. */
  follow_end_check(e, 769.5);
  assert(e->fill_past == 1 && !e->fill_end);

  /* First fill_next emits event 6 (2.1: event 5 is edit map) and sets fill_end = 1. */
  fill_next(e, 1, 10.0);
  assert(e->fill_end == 1);
  int st = 0, ms = 0;
  assert(dts_engine_external_follow_poll(e, &st, &ms) == 6 && st == FW_FILL && ms == 270000);
  assert(dts_engine_external_follow_poll(e, &st, &ms) == 0);

  /* Subsequent fill_next does nothing (no repeated event 6, no rearm). */
  e->fill_rearm_at = 0;
  fill_next(e, 1, 10.0);
  assert(dts_engine_external_follow_poll(e, &st, &ms) == 0 && e->fill_rearm_at == 0);

  /* Edit-map event 5 remains completely disjoint on the same engine. */
  { int64_t ini[2] = { 0, 200000000000LL };
    int mm[2] = { 270000, 271500 };
    e->ext_stream = -1; donor_stub.fmt = NULL;
    dts_engine_external_map(e, 2, ini, mm);
    map_due(e, 205000000000LL);
    assert(dts_engine_external_follow_poll(e, &st, &ms) == 5 && ms == 271500); }

  e->ext = NULL;
  e->fw = NULL;
  dts_engine_destroy(e);
  puts("ok    #29 follow_end_check event 6 once-only and disjoint from edit-map event 5");
}

int main(void) {
  test_anc_max();
  test_donor_env();
  test_match_to_fill_and_mt_fine();
  test_follow_end_check_event6();
  puts("dts_p2a_p2b_unit: all checks passed");
  return 0;
}
