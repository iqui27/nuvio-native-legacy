/* Testes exaustivos C99 puro (zero SDL) para Onda 0.5 do Fluxo 10:
 * - 100% dos asserts do oraculo test_motion_f10.c
 * - 499/500/501 ms, repeticao, perda de foco, consumo do key-up, recuo P-17
 * - Interrupcao em q4, M1..M15 normal e reduzido (120 ms)
 * - Foco por ID sem reutilizar destrutiva, guarda 1-direcao/descarte OK/Back
 * - Perfil infantil bloqueado no despacho, N05 sobrevivendo a 4000 ms, N02 pos-posse
 * - Contagem C-01..C-04 zero sob pergunta, qrGen obsoleto rejeitado, sucessor confirmado
 */
#include "juntos_mov.h"
#include "juntos_regras.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int approx(double a, double b, double eps) {
  return fabs(a - b) <= eps;
}

static void test_oracle_exact(void) {
  int r, q;
  for (r = 0; r < 2; ++r) {
    for (q = 0; q <= 24; ++q) {
      double ms = q * 1000.0 / 60.0;
      F10Frame a = f10_open(ms, r);
      F10Frame b = f10_close(ms, 1.0, r);
      F10Frame back;
      assert(a.input == (q >= (r ? 4 : 7)) && a.focus == a.input);
      assert((a.g == 1.0) == (q >= (r ? 8 : 20)));
      assert(b.focus == (q >= (r ? 4 : 6)) && b.input == (q >= (r ? 8 : 11)));
      back = f10_close(0.0, a.g, r);
      assert(back.g == a.g && back.body == a.body);
      assert(f10_close(180.0, a.g, r).input);
    }
  }
  assert(f10_seconds(12000u, 0u) == 12u && f10_seconds(12000u, 2999u) == 10u);
  assert(f10_seconds(12000u, 3000u) == 9u && f10_seconds(12000u, 12001u) == 0u);
  assert(f10_seconds(3000u, 2100u) == 1u && f10_seconds(3000u, 3000u) == 0u);
  {
    F10Press p = { 0u, 0 };
    f10_down(&p, 0u, 0);
    assert(f10_press(&p, 499u, 1) == F10_SHORT);
    f10_down(&p, 1000u, 0);
    f10_down(&p, 1400u, 1);
    assert(f10_press(&p, 1499u, 0) == F10_NONE && f10_press(&p, 1500u, 0) == F10_TRAY);
    assert(f10_press(&p, 1600u, 1) == F10_NONE);
    f10_down(&p, 2000u, 0);
    assert(f10_press(&p, 2500u, 1) == F10_TRAY);
    f10_down(&p, 3000u, 0);
    p.active = 0;
    assert(f10_press(&p, 3600u, 1) == F10_NONE);
  }
}

static void test_hold_499_500_501_and_m8(void) {
  F10Press p = { 0u, 0 };
  /* 499 ms: short tap, ring at 250 ms = 50% (P-17), recoil 120 ms */
  f10_down(&p, 1000u, 0);
  assert(approx(f10_m8_ring_hold(&p, 1250u), 0.5, 1e-9));
  assert(approx(f10_m8_ring_hold(&p, 1499u), 499.0 / 500.0, 1e-9));
  assert(f10_press(&p, 1499u, 1) == F10_SHORT);
  assert(p.active == 0);
  assert(approx(f10_m8_ring_recoil(0.5, 60.0, 0), 0.25, 1e-9));
  assert(approx(f10_m8_ring_recoil(0.5, 120.0, 0), 0.0, 1e-9));
  assert(approx(f10_m8_ring_recoil(0.5, 0.0, 1), 0.0, 1e-9)); /* reduced: instant disappear */

  /* 500 ms tick opens tray and consumes key-up at 501 ms and later */
  f10_down(&p, 2000u, 0);
  f10_down(&p, 2200u, 1); /* repeat ignored */
  f10_down(&p, 2300u, 0); /* duplicate down while active ignored */
  assert(p.down == 2000u);
  assert(f10_press(&p, 2499u, 0) == F10_NONE);
  assert(f10_press(&p, 2500u, 0) == F10_TRAY);
  assert(f10_press(&p, 2501u, 1) == F10_NONE);

  /* 501 ms key-up without prior tick opens tray once */
  f10_down(&p, 5000u, 0);
  assert(f10_press(&p, 5501u, 1) == F10_TRAY);
  assert(f10_press(&p, 5502u, 1) == F10_NONE);

  /* Focus loss cancels press completely */
  f10_down(&p, 6000u, 0);
  assert(approx(f10_m8_ring_hold(&p, 6250u), 0.5, 1e-9));
  f10_press_cancel(&p);
  assert(f10_m8_ring_hold(&p, 6400u) == 0.0);
  assert(f10_press(&p, 6600u, 1) == F10_NONE);

  /* Monotonic clock guard (now < down) */
  f10_down(&p, 9000u, 0);
  assert(f10_press(&p, 8999u, 1) == F10_NONE);
  assert(p.active == 1);
  f10_press_cancel(&p);

  /* Tray rects (P-02 normal vs P-21 kids) & ring exit alpha = 1 - g */
  {
    F10Rect rn = f10_m8_tray_rect(0, 1.0, 0);
    F10Rect rk = f10_m8_tray_rect(1, 1.0, 0);
    F10Rect rred = f10_m8_tray_rect(0, 0.0, 1);
    assert(rn.x == 672.0 && rn.y == 31.0 && rn.w == 1200.0 && rn.h == 80.0);
    assert(rk.x == 1200.0 && rk.y == 31.0 && rk.w == 672.0 && rk.h == 80.0);
    assert(rred.x == 672.0 && rred.w == 1200.0);
    assert(approx(f10_m8_ring_tray_alpha(0.0), 1.0, 1e-9));
    assert(approx(f10_m8_ring_tray_alpha(0.764), 0.236, 1e-9));
    assert(approx(f10_m8_ring_tray_alpha(1.0), 0.0, 1e-9));
  }
}

static void test_q4_reversal_and_m1_m2_m15(void) {
  int r;
  for (r = 0; r < 2; ++r) {
    F10Surface s;
    uint64_t q4_ms = 67u; /* ~q4 = 66.67 ms */
    F10Frame open_q4, back0, back_end;
    f10_surf_reset(&s);
    f10_surf_open(&s, 1000u);
    open_q4 = f10_surf_eval(&s, 1000u + q4_ms, r);
    if (!r) {
      assert(approx(open_q4.g, 0.609, 0.01));   /* 1 - (1 - 67/320)^4 */
      assert(!open_q4.input);
    } else {
      assert(open_q4.input); /* reduced q4 already >= 0.5 */
    }
    back0 = f10_surf_close(&s, 1000u + q4_ms, r);
    assert(approx(back0.g, open_q4.g, 1e-12));
    assert(approx(back0.body, open_q4.body, 1e-12));
    back_end = f10_surf_eval(&s, 1000u + q4_ms + 200u, r);
    assert(back_end.g == 0.0 && back_end.input == 1 && s.active == 0);
    /* Abrir de novo no meio do fechamento continua do ponto em que estava. */
    f10_surf_open(&s, 2000u);
    (void)f10_surf_eval(&s, 2400u, r);
    (void)f10_surf_close(&s, 2400u, r);
    back0 = f10_surf_eval(&s, 2460u, r);
    assert(back0.g > 0.1 && back0.g < 0.9);
    f10_surf_open(&s, 2460u);
    assert(approx(f10_surf_eval(&s, 2460u, r).g, back0.g, 0.02));
    assert(f10_surf_eval(&s, 2460u + 320u, r).g == 1.0);
  }

  /* M1d: L-12 (497) -> L-13 (1001) = 497 + 504 * g */
  {
    F10M1dPose p0 = f10_m1d_pose(f10_open(0.0, 0), 1, 0);
    F10M1dPose p20 = f10_m1d_pose(f10_open(320.0, 0), 1, 0);
    F10M1dPose ps = f10_m1d_pose(f10_open(320.0, 0), 0, 0);
    F10M1dPose pr = f10_m1d_pose(f10_open(0.0, 1), 1, 1);
    assert(p0.rect.x == 1112.0 && p0.rect.y == 31.0 && p0.rect.w == 760.0 && approx(p0.rect.h, 497.0, 1e-9));
    assert(approx(p20.rect.h, 1001.0, 1e-9) && approx(p20.veil, 0.45, 1e-9));
    assert(approx(ps.veil, 0.42, 1e-9));
    assert(approx(pr.rect.h, 1001.0, 1e-9));
  }

  /* M2: Pergunta 540,399 . 840x283 */
  {
    F10M2Pose m2n = f10_m2_pose(f10_rect_island_rest(), f10_rect_pergunta(), f10_open(320.0, 0), 1, 1, 0);
    F10M2Pose m2r = f10_m2_pose(f10_rect_island_rest(), f10_rect_pergunta(), f10_open(0.0, 1), 0, 1, 1);
    assert(m2n.rect.x == 540.0 && m2n.rect.y == 399.0 && m2n.rect.w == 840.0 && m2n.rect.h == 283.0);
    assert(approx(m2n.veil, 0.45, 1e-9));
    assert(m2r.rect.x == 540.0 && m2r.rect.y == 399.0);
  }

  /* M15: D-01 T39 Detail capsule -> Sala descartada + avatar fade */
  {
    F10M15Pose d0 = f10_m15_eval(f10_open(0.0, 0), 0);
    F10M15Pose d1 = f10_m15_eval(f10_open(320.0, 0), 0);
    F10M15Pose dr = f10_m15_eval(f10_open(60.0, 1), 1);
    assert(d0.rect.x == 1683.0 && d0.rect.y == 31.0 && d0.rect.w == 189.0 && d0.rect.h == 64.0);
    assert(d0.avatar_alpha == 0.0);
    assert(d1.rect.x == 1472.0 && d1.rect.y == 31.0 && d1.rect.w == 400.0 && d1.rect.h == 64.0);
    assert(d1.avatar_alpha == 1.0 && d1.content_alpha == 1.0);
    assert(dr.rect.x == 1472.0 && dr.rect.w == 400.0 && approx(dr.avatar_alpha, 0.5, 1e-9));
  }
}

static void test_m3_m4_m5_m6_m7_m9_m10_m12_m13_m14(void) {
  /* M3: 860 ms arrival, mid-flight reverse, reduced 120 ms */
  {
    F10SeatAnim sa = { 0.0, 0 };
    F10SeatPose p;
    f10_m3_step(&sa, 300.0, 1, 0);
    p = f10_m3_eval(&sa, 0);
    assert(p.dy < 0.0 && p.dy > -20.0 && p.alpha > 0.5 && p.avatar_scale > 0.9 && p.avatar_scale < 1.0);
    /* Mid-flight departure reverses smoothly from 300 ms */
    f10_m3_step(&sa, 150.0, 0, 0);
    assert(approx(sa.t_ms, 150.0, 1e-9));
    p = f10_m3_eval(&sa, 0);
    assert(p.light == 0.0 && approx(p.avatar_scale, 0.9, 1e-9));
    /* Settled arrival -> reverse first 260 ms drops only light */
    sa.t_ms = 860.0;
    f10_m3_step(&sa, 260.0, 0, 0);
    p = f10_m3_eval(&sa, 0);
    assert(approx(p.alpha, 1.0, 1e-9) && approx(p.dy, 0.0, 1e-9) && p.light < 1.0);
    /* Reduced: no drop/scale, 120 ms alpha */
    sa.t_ms = 0.0;
    f10_m3_step(&sa, 60.0, 1, 1);
    p = f10_m3_eval(&sa, 1);
    assert(p.dy == 0.0 && p.avatar_scale == 1.0 && approx(p.alpha, 0.5, 1e-9));
  }

  /* M4: 110+110 ms non-overlapping swap + mid-swap re-trigger skips intermediate */
  {
    F10SwapAnim sw;
    F10SwapPose sp;
    f10_m4_init(&sw, 1);
    f10_m4_trigger(&sw, 2, 0);
    sp = f10_m4_step(&sw, 55.0, 0);
    assert(sp.shown_id == 1 && approx(sp.alpha, 0.5, 1e-6) && sp.dy < 0.0);
    /* Trigger id=3 while still fading out id=1 -> id=2 MUST NEVER appear! */
    f10_m4_trigger(&sw, 3, 0);
    sp = f10_m4_step(&sw, 55.0, 0); /* hits 110 ms -> enters phase 2 with id=3 */
    assert(sp.shown_id == 3 && approx(sp.alpha, 0.0, 1e-6));
    sp = f10_m4_step(&sw, 110.0, 0);
    assert(sp.shown_id == 3 && approx(sp.alpha, 1.0, 1e-6) && sp.dy == 0.0 && sp.swapping == 0);
    /* Reduzido: a mesma troca em 60 + 60 ms, sem deslocar */
    f10_m4_trigger(&sw, 4, 1);
    sp = f10_m4_step(&sw, 30.0, 1);
    assert(sp.shown_id == 3 && approx(sp.alpha, 0.5, 1e-6) && sp.dy == 0.0);
    sp = f10_m4_step(&sw, 90.0, 1);
    assert(sp.shown_id == 4 && sp.alpha == 1.0 && sp.dy == 0.0);
  }

  /* M5: Countdown entrance, digit swap 110+110, exit 160/320, drop cancel */
  {
    F10M5Enter e0 = f10_m5_enter(0.0, 1, 0);
    F10M5Enter e1 = f10_m5_enter(320.0, 1, 0);
    F10M5Enter es = f10_m5_enter(320.0, 0, 0);
    F10M5Digit d_out = f10_m5_digit_swap(55.0, 3, 2, 0);
    F10M5Digit d_in  = f10_m5_digit_swap(165.0, 3, 2, 0);
    F10M5Digit d_red = f10_m5_digit_swap(10.0, 3, 2, 1);
    F10M5Exit  ex160 = f10_m5_exit_to_cinema(160.0, 1, 0);
    F10M5Exit  ex320 = f10_m5_exit_to_cinema(320.0, 1, 0);
    F10M5Cancel cn   = f10_m5_cancel(0.0, 1.0, 0);
    assert(approx(e0.veil, 0.30, 1e-9) && e0.digit_alpha == 0.0);
    assert(approx(e1.veil, 0.60, 1e-9) && approx(e1.digit_alpha, 1.0, 1e-9) && approx(e1.digit_scale, 1.0, 1e-9));
    assert(es.veil == 0.0); /* Solid: flat background, no veil */
    assert(d_out.digit == 3 && d_out.phase == 1 && d_out.scale < 1.0 && d_out.scale >= 0.92);
    assert(d_in.digit == 2 && d_in.phase == 2 && d_in.scale > 1.0 && d_in.scale <= 1.08);
    assert(d_red.digit == 2 && d_red.alpha == 1.0 && d_red.scale == 1.0);
    assert(approx(ex160.content_alpha, 0.0, 1e-9));
    assert(approx(ex320.veil, 0.30, 1e-9) && ex320.cinema_ready == 1);
    assert(approx(cn.offline_disc_alpha, 0.40, 1e-9));
  }

  /* M6: Cinema -> player spring k=4.5, 1-cmd queue delivered at q34, settled at q62 */
  {
    F10M6Queue q;
    F10M6Frame f33 = f10_m6_eval(33.0 * 1000.0 / 60.0, 1, 0);
    F10M6Frame f34 = f10_m6_eval(34.0 * 1000.0 / 60.0, 1, 0);
    F10M6Frame f62 = f10_m6_eval(62.0 * 1000.0 / 60.0, 1, 0);
    F10M6Frame fr4 = f10_m6_eval(4.0 * 1000.0 / 60.0, 0, 1);
    F10M6Frame fr8 = f10_m6_eval(8.0 * 1000.0 / 60.0, 0, 1);
    assert(!f33.deliver_queued && f34.deliver_queued && f62.settled);
    assert(fr4.deliver_queued && fr8.settled);
    f10_m6_queue_begin(&q);
    assert(f10_m6_queue_push(&q, 42) == 1);
    assert(f10_m6_queue_push(&q, 99) == 0); /* max 1 command */
    assert(f10_m6_queue_deliver(&q, &f33) == 0);
    assert(f10_m6_queue_deliver(&q, &f34) == 42);
    assert(f10_m6_queue_deliver(&q, &f62) == 0 && q.active == 0);
  }

  /* M7: Chat lines y131 -> y147, dx +24 -> 0, stack 52 px */
  {
    F10M7LinePose l0 = f10_m7_line_eval(0.0, 2500.0, 0);
    F10M7LinePose l1 = f10_m7_line_eval(220.0, 2280.0, 0);
    F10M7LinePose lr = f10_m7_line_eval(60.0, 2440.0, 1);
    assert(approx(f10_m7_base_y(0.0, 0), 131.0, 1e-9));
    assert(approx(f10_m7_base_y(1.0, 0), 147.0, 1e-9));
    assert(approx(f10_m7_base_y(0.1, 1), 147.0, 1e-9));
    assert(approx(l0.dx, 24.0, 1e-9) && l0.alpha == 0.0);
    assert(approx(l1.dx, 0.0, 1e-9) && approx(l1.alpha, 1.0, 1e-9));
    assert(lr.dx == 0.0 && approx(lr.alpha, 0.5, 1e-9));
    assert(approx(f10_m7_slot_y_step(131.0, 1, 131.0, 0.016, 1), 183.0, 1e-9));
  }

  /* M9 / M11: Island width retarget & crossfade alpha sum == 1 */
  {
    double oa = 0.0, na = 0.0;
    assert(approx(f10_m9_width(173.0, 453.0, 0.5, 0), 313.0, 1e-9));
    assert(approx(f10_m9_width(173.0, 453.0, 0.1, 1), 453.0, 1e-9));
    f10_m9_swap_alpha(0.41, &oa, &na);
    assert(approx(oa + na, 1.0, 1e-12) && approx(oa, 0.59, 1e-12));
    assert(f10_rect_n05().x == 1419.0 && f10_rect_n05().w == 453.0 && f10_rect_n05().h == 64.0);
  }

  /* M10 / M10b: Spinner arc, freeze/resume exact phase, 220 ms resolve */
  {
    F10Spinner sp;
    F10SpinnerPose p1, p2, p3, pr;
    f10_m10_reset(&sp);
    p1 = f10_m10_step(&sp, 275.0, 0, 0, 0); /* 1/4 turn */
    assert(approx(p1.start_turns, 0.25, 1e-9) && approx(p1.sweep_turns, 0.25, 1e-9));
    /* M10b freeze holds phase with 0 lag */
    p2 = f10_m10_step(&sp, 500.0, 1, 0, 0);
    assert(approx(p2.start_turns, 0.25, 1e-9));
    /* Resolve closes arc from frozen angle (0.25) in 220 ms; icon enters 110..220 */
    p3 = f10_m10_step(&sp, 110.0, 0, 1, 0);
    assert(approx(p3.start_turns, 0.25, 1e-9) && approx(p3.icon_alpha, 0.0, 1e-9) && !p3.done);
    p3 = f10_m10_step(&sp, 110.0, 0, 1, 0);
    assert(approx(p3.sweep_turns, 0.0, 1e-9) && approx(p3.icon_alpha, 1.0, 1e-9) && p3.done);
    /* Reduced: sinusoidal pulse 0.6..1.0 */
    /* M10: anel parado nos três marcos da prancha (0, 550 e 1100 ms).
     * A fase da pulsação nunca vira ângulo ao resolver em modo reduzido. */
    f10_m10_reset(&sp);
    pr = f10_m10_step(&sp, 0.0, 0, 0, 1);
    assert(approx(pr.start_turns, 0.0, 1e-9) && approx(pr.ring_alpha, 1.0, 1e-6));
    pr = f10_m10_step(&sp, 275.0, 0, 0, 1);
    assert(approx(pr.ring_alpha, 0.8, 1e-6));
    pr = f10_m10_step(&sp, 275.0, 0, 0, 1);
    assert(approx(pr.start_turns, 0.0, 1e-9) && approx(pr.ring_alpha, 0.6, 1e-6));
    pr = f10_m10_step(&sp, 500.0, 1, 0, 1);
    assert(approx(pr.ring_alpha, 0.6, 1e-6));
    pr = f10_m10_step(&sp, 550.0, 0, 0, 1);
    assert(approx(pr.ring_alpha, 1.0, 1e-6));
    (void)f10_m10_step(&sp, 275.0, 0, 0, 1);
    pr = f10_m10_step(&sp, 60.0, 0, 1, 1);
    assert(approx(pr.start_turns, 0.0, 1e-9) && approx(pr.icon_alpha, 0.5, 1e-6));
    assert(approx(pr.ring_alpha, 0.5, 1e-6));
    pr = f10_m10_step(&sp, 60.0, 0, 1, 1);
    assert(pr.done && pr.icon_alpha == 1.0 && pr.ring_alpha == 0.0);
  }

  /* M12, M13, M14 */
  {
    double g = 0.0;
    F10ArtFade fade = f10_m14_at(0);
    F10M12Pose p12, p12r;
    g = f10_m12_step(g, 1, 0.12, 0); /* 1 - exp(-3) ~= 0.9502 */
    assert(approx(g, 0.9502, 0.002));
    p12 = f10_m12_pose(1.0, 0);
    p12r = f10_m12_pose(1.0, 1);
    assert(approx(p12.scale, 1.05, 1e-9) && approx(p12.lift_y, -8.0, 1e-9));
    assert(approx(p12r.scale, 1.0, 1e-9) && approx(p12r.lift_y, 0.0, 1e-9));

    assert(approx(f10_m13_scale(0.0, 0), 1.0, 1e-9));
    assert(approx(f10_m13_scale(9.0, 0), 1.0 + 0.04 * (1.0 - exp(-1.0)), 1e-6));
    assert(approx(f10_m13_scale(27.0, 1), 1.0, 1e-9));

    /* M14: inverter no quadro 6 usa a opacidade visível como nova origem. */
    double antes = f10_m14_step(&fade, 1, 100.0, 0);
    assert(approx(antes, 0.23193359375, 1e-9));
    assert(approx(f10_m14_step(&fade, 0, 0.0, 0), antes, 1e-9));
    assert(approx(f10_m14_step(&fade, 0, 2000.0 / 60.0, 0), 0.13, 0.005));
    assert(f10_m14_step(&fade, 0, 3000.0 / 60.0, 0) == 0.0);
    assert(approx(f10_m14_step(&fade, 1, 160.0, 0), 0.5, 1e-9));
    assert(approx(f10_m14_step(&fade, 0, 160.0, 0), 0.0, 1e-9)); /* reversible mid-way */
    assert(approx(f10_m14_step(&fade, 1, 60.0, 1), 0.5, 1e-9));  /* reduced 120 ms */
    assert(approx(f10_m14_step(&fade, 1, 0.0, 0), 0.5, 1e-9));
    assert(approx(f10_m14_step(&fade, 1, 80.0, 0), 0.75, 1e-9));
    assert(approx(f10_m14_step(&fade, 0, 0.0, 1), 0.75, 1e-9));
    assert(approx(f10_m14_step(&fade, 0, 30.0, 1), 0.5, 1e-9));
    assert(f10_m14_step(&fade, 1, 60.0, 1) == 1.0);
  }
}

static void test_focus_by_id_never_destructive(void) {
  F10FocusItem before[4];
  F10FocusItem after[3];
  F10FocusAnchor anchor;
  int idx;

  memset(before, 0, sizeof before);
  before[0] = (F10FocusItem){ F10_FK_MEMBER, F10_ACT_NONE, "u-eu", 1, 0 };
  before[1] = (F10FocusItem){ F10_FK_MEMBER, F10_ACT_NONE, "u-rafa", 1, 0 };
  before[2] = (F10FocusItem){ F10_FK_ACTION, F10_ACT_CONVIDAR, "", 1, 0 };
  before[3] = (F10FocusItem){ F10_FK_ACTION, F10_ACT_ENCERRAR_SALA, "", 1, 1 };

  /* Focus on member "u-rafa" at index 1 */
  f10_focus_capture(&anchor, before, 4, 1);

  /* Case 1: Rafa leaves -> M3 moves focus to member on the left (u-eu, idx 0) */
  after[0] = before[0];
  after[1] = before[3]; /* Destructive action shifted into index 1! */
  after[2] = before[2];
  idx = f10_focus_resolve(after, 3, &anchor, F10_ACT_CONVIDAR);
  assert(idx == 0 && strcmp(after[idx].member_id, "u-eu") == 0 && !after[idx].destructive);

  /* Case 2: Action at index 1 removed, destructive action takes index 1 -> MUST NOT land on destructive! */
  {
    F10FocusItem opt_before[3] = {
      { F10_FK_ACTION, F10_ACT_CHAMAR_ALGUEM, "", 1, 0 },
      { F10_FK_ACTION, F10_ACT_COMECAR_SEM,   "", 1, 0 },
      { F10_FK_ACTION, F10_ACT_SAIR_SALA,     "", 1, 1 }
    };
    F10FocusItem opt_after[2] = {
      { F10_FK_ACTION, F10_ACT_CHAMAR_ALGUEM, "", 1, 0 },
      { F10_FK_ACTION, F10_ACT_SAIR_SALA,     "", 1, 1 } /* now at index 1! */
    };
    f10_focus_capture(&anchor, opt_before, 3, 1); /* focused "Comecar sem Rafa" */
    idx = f10_focus_resolve(opt_after, 2, &anchor, F10_ACT_CHAMAR_ALGUEM);
    assert(idx == 0 && opt_after[idx].action_id == F10_ACT_CHAMAR_ALGUEM && !opt_after[idx].destructive);
  }

  /* Case 3: Material switch Glass disables "Arte do titulo no fundo" -> falls back to safe enabled row */
  {
    F10FocusItem aj[2] = {
      { F10_FK_ACTION, F10_ACT_ENTRAR_CODIGO, "", 1, 0 },
      { F10_FK_ACTION, F10_ACT_ARTE_FUNDO,    "", 1, 0 }
    };
    f10_focus_capture(&anchor, aj, 2, 1);
    aj[1].enabled = 0; /* Glass: readonly */
    idx = f10_focus_resolve(aj, 2, &anchor, F10_ACT_ESCOLHER_TITULO);
    assert(idx == 0 && aj[idx].action_id == F10_ACT_ENTRAR_CODIGO);
  }
}

static void test_open_guard_and_kids_and_n05_n02_and_cd_and_qr(void) {
  /* 1. Opening guard: <=1 direction queued, OK discarded, Back reverts */
  {
    F10OpenGuard g;
    F10Frame q4 = f10_open(4.0 * 1000.0 / 60.0, 0);
    F10Frame q7 = f10_open(7.0 * 1000.0 / 60.0, 0);
    f10_open_guard_begin_open(&g);
    assert(f10_open_guard_input(&g, &q4, F10_IN_OK, F10_DIR_NONE) == F10_GR_DISCARDED_OK);
    assert(f10_open_guard_input(&g, &q4, F10_IN_DIR, F10_DIR_DOWN) == F10_GR_QUEUED_DIR);
    assert(f10_open_guard_input(&g, &q4, F10_IN_DIR, F10_DIR_RIGHT) == F10_GR_IGNORE);
    assert(f10_open_guard_flush(&g, &q4) == F10_DIR_NONE);
    assert(f10_open_guard_flush(&g, &q7) == F10_DIR_DOWN);
    assert(f10_open_guard_flush(&g, &q7) == F10_DIR_NONE);

    f10_open_guard_begin_open(&g);
    assert(f10_open_guard_input(&g, &q4, F10_IN_DIR, F10_DIR_LEFT) == F10_GR_QUEUED_DIR);
    assert(f10_open_guard_input(&g, &q4, F10_IN_BACK, F10_DIR_NONE) == F10_GR_REVERT_CLOSE);
    assert(g.queued_dir == F10_DIR_NONE && g.closing == 1);
  }

  /* 2. Kids profile blocked at event dispatch & display (P-20/P-21) */
  {
    assert(f10_kids_allow_send(1, F10_MSG_REACTION) == 1);
    assert(f10_kids_allow_send(1, F10_MSG_PHRASE) == 0);
    assert(f10_kids_allow_send(1, F10_MSG_CHAT) == 0);
    assert(f10_kids_allow_display(1, F10_MSG_REACTION) == 1);
    assert(f10_kids_allow_display(1, F10_MSG_PHRASE) == 0);
    assert(f10_kids_allow_display(1, F10_MSG_CHAT) == 0);
    assert(f10_tray_item_count(1) == 5 && f10_tray_item_count(0) == 8);
    assert(f10_kids_allow_send(0, F10_MSG_PHRASE) == 1 && f10_kids_allow_send(0, F10_MSG_CHAT) == 1);
  }

  /* 3. N05 survives 4000 ms common toast, member return cleans P-13, N02 P-14->P-15 only after ownership */
  {
    F10IslandState st;
    f10_island_reset(&st);
    f10_n05_start(&st, 1000u, 20, "u-rafa", "Rafa");
    f10_toast_start(&st, 1000u, 4000u, "juntos:aviso");
    /* At t = 5500 ms (past 4000 ms toast!), toast expires but N05 is still alive at 16 s! */
    f10_toast_tick(&st, 5500u);
    assert(st.toast_active == 0);
    assert(st.n05_active == 1);
    assert(f10_n05_tick(&st, 5500u) == 16u);
    /* Member returns during P-13 -> removes obsolete wait */
    assert(f10_n05_member_returned(&st, "u-bia") == 0);
    assert(f10_n05_member_returned(&st, "u-rafa") == 1);
    assert(st.n05_active == 0);

    /* N05 reaching 0 NEVER sets N02 ownership (P-15) */
    f10_n05_start(&st, 10000u, 12, "u-rafa", "Rafa");
    assert(f10_n05_tick(&st, 22000u) == 0u && st.n05_active == 0);
    assert(f10_n02_show_p15(&st) == 0);

    /* N02 P-14 reaching 0 does NOT show P-15 until confirmed ownership */
    f10_n02_start(&st, 30000u, 24, "Ana", "u-eu", 1);
    assert(f10_n02_seconds(&st, 30000u) == 24u);
    assert(f10_n02_seconds(&st, 54000u) == 0u);
    assert(f10_n02_show_p15(&st) == 0);
    f10_n02_confirm_ownership(&st, 1);
    assert(f10_n02_show_p15(&st) == 1);
  }

  /* 4. Monotonic countdown C-01..C-04: Back does not pause server; zero under dialog reveals C-04 on close */
  {
    F10Countdown cd;
    f10_cd_start(&cd, 13000u, 10000u);
    assert(cd.active == 1 && cd.last_digit == 3);
    /* Delayed tick skips digit 2 straight to 1 */
    assert(f10_cd_tick(&cd, 12100u) == 1);
    /* Back opens "Sair da sala?" without suspending deadline */
    f10_cd_press_back(&cd);
    assert(cd.ask_exit_open == 1 && cd.deadline_ms == 13000u);
    /* Zero arrives while dialog is open -> held until Ficar closes dialog */
    assert(f10_cd_tick(&cd, 13000u) == 0);
    assert(cd.zero_under_dialog == 1 && cd.reveal_cinema == 0);
    assert(f10_cd_close_dialog_stay(&cd, 13200u) == 1);
    assert(cd.reveal_cinema == 1 && cd.active == 0 && cd.ask_exit_open == 0);
  }

  /* 5. qrGen obsolete rejection, L-07 N04 invalidation, session_gen & dedup */
  {
    F10GenGuard gg;
    uint32_t g1, g2;
    f10_gen_init(&gg);
    assert(f10_gen_accept_session(&gg, gg.session_gen) == 1);
    g1 = f10_qr_begin_request(&gg);
    g2 = f10_qr_begin_request(&gg);
    assert(g2 != g1);
    /* Stale g1 response rejected, current g2 accepted */
    assert(f10_qr_accept_response(&gg, g1, 1000u) == 0);
    assert(f10_qr_accept_response(&gg, g2, 1000u) == 1);
    assert(f10_qr_is_expired(&gg, 1000u + F10_QR_TTL_MS - 1u) == 0);
    assert(f10_qr_is_expired(&gg, 1000u + F10_QR_TTL_MS) == 1);
    /* Expiry invalidates g2 so late replies for g2 are rejected too */
    assert(f10_qr_expire_if_due(&gg, 1000u + F10_QR_TTL_MS) == 1);
    assert(f10_qr_accept_response(&gg, g2, 1000u + F10_QR_TTL_MS + 10u) == 0);
    /* Event dedup */
    assert(f10_dedup_event(&gg, "pedido:u-bia", 5000u, 3000u) == 1);
    assert(f10_dedup_event(&gg, "pedido:u-bia", 6000u, 3000u) == 0);
    assert(f10_dedup_event(&gg, "pedido:u-bia", 8000u, 3000u) == 1);
    /* Next session invalidates old session_gen */
    {
      uint32_t old_s = gg.session_gen;
      f10_gen_next_session(&gg);
      assert(f10_gen_accept_session(&gg, old_s) == 0);
    }
  }

  /* 6. Confirmed successor (P-07), Companion P-16 & Trava T41 license */
  {
    F10MemberBrief mem[3] = {
      { "u-eu",   "Ana",  1, 1 },
      { "u-rafa", "Rafa", 1, 0 },
      { "u-bia",  "Bia",  0, 0 }
    };
    char out[64];
    assert(f10_next_controller_name(mem, 3, "u-eu", "", out, sizeof out) == 0);
    assert(f10_next_controller_name(mem, 3, "u-eu", "u-bia", out, sizeof out) == 0); /* offline */
    assert(f10_next_controller_name(mem, 3, "u-eu", "u-rafa", out, sizeof out) == 1);
    assert(strcmp(out, "Rafa") == 0);
    assert(f10_companion_can_show_p16(0, "iPhone de Ana") == 0);
    assert(f10_companion_can_show_p16(1, "iPhone de Ana") == 1);
    assert(f10_trava_license_allows_play(1, 0) == 0);
    assert(f10_trava_license_allows_play(1, 1) == 1);
  }
}

int main(void) {
  test_oracle_exact();
  test_hold_499_500_501_and_m8();
  test_q4_reversal_and_m1_m2_m15();
  test_m3_m4_m5_m6_m7_m9_m10_m12_m13_m14();
  test_focus_by_id_never_destructive();
  test_open_guard_and_kids_and_n05_n02_and_cd_and_qr();
  puts("OK: abertura, retorno, interrupcao q4, movimento reduzido, M1-M15, foco ID, infantil, N05/N02, contagem, qrGen e OK 499/500/501.");
  return 0;
}
