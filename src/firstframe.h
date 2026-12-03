// HAS THE FIRST FRAME ARRIVED YET?
//
// The Tizen 4-6.5 demuxer is not ready when the host says `Start`: EV_TOCANDO means
// the host accepted the command, and `pronto` only means the prepare returned. A
// seek, an audio write or a subtitle write issued before a frame decodes either
// gets refused or lands and is thrown away, which is the defect this gate exists
// to prevent.
//
// MEASURING AN ABSOLUTE POSITION DOES NOT WORK, and that is the subtle part. The
// obvious test is `pos >= 0.25`, and it is right for a fresh open at 0 s. On a
// RESUMED episode the player reports the resume target immediately, so the first
// sample right after `pronto` already reads 2730 s and the gate opens on a
// session with no frame decoded. Every measurement keyed off it then inherits the
// error: the subtitle settle window starts too early, and `[video] tpk: first
// frame at 2730.12s` is printed one tick in.
//
// So the evidence is ADVANCEMENT, not magnitude. Record the first position seen
// after the player reports ready and require that the clock has moved away from
// it. That is the same test for a fresh open (0 -> 0.25) and a resume
// (2730 -> 2730.25), and it cannot be satisfied by a static number.
//
// Pure and SDL-free, so tests/firstframe.sh drives both cases without a TV.
#ifndef NV_FIRSTFRAME_H
#define NV_FIRSTFRAME_H

// How far the clock must move past the first sample to count as a decoded frame.
// A tenth of a second is under one frame at 30 fps and well under the 250 ms the
// old absolute test used, so the gate does not delay a healthy open.
#define NV_FIRSTFRAME_DELTA_S 0.10
// Larger than this in a single step is a seek or resume jump (e.g. 0 -> 2730 s
// when the host's resume seek lands after pronto), not playback advancement.
#define NV_FIRSTFRAME_JUMP_S  5.0

typedef struct {
  int    sampled;      // 0 until the first position after ready is recorded
  int    arrived;      // 1 once advancement proved a frame
  double base_s;       // the first position seen after the player reported ready
} NvFirstFrame;

// Forget everything: a new open, a reopen, a source change or the next episode.
// The gate must not carry `arrived` across a session, or the next file would be
// treated as already playing and every operation would fire early again.
static inline void nv_firstframe_reset(NvFirstFrame *f) {
  if (!f) return;
  f->sampled = 0;
  f->arrived = 0;
  f->base_s = 0.0;
}

// One sample per frame. `ready` is the player's prepare having returned, which is
// the earliest point a position means anything at all; `pos_s` is the position the
// player reports right now. Returns 1 once a frame is proven.
static inline int nv_firstframe_step(NvFirstFrame *f, int ready, double pos_s) {
  double d;
  if (!f || !ready) return 0;
  if (f->arrived) return 1;
  if (!(pos_s >= 0.0)) return 0;                // reject negative sentinels and NaN
  if (!f->sampled) {
    f->sampled = 1;
    f->base_s = pos_s;
    return 0;
  }
  d = pos_s - f->base_s;
  if (d < 0.0 || d > NV_FIRSTFRAME_JUMP_S) {   // seek or resume jump: re-base
    f->base_s = pos_s;
    return 0;
  }
  if (d >= NV_FIRSTFRAME_DELTA_S) {
    f->arrived = 1;
    return 1;
  }
  return 0;
}

// Runtime gate for the shared libnuvio.so (non-NV_TPK40): strictly Tizen 6.0
// and 6.5. Tizen 7.0+ (including the shared NuvioTpk65 host on 7.0) and
// unknown versions (0.0) stay on upstream behavior. Tizen 4/5 uses the
// dedicated NV_TPK40 build and keeps the gate unconditionally on.
static inline int nv_firstframe_tizen_ativo(int tizen_maior, int tizen_menor) {
  return tizen_maior == 6 && (tizen_menor == 0 || tizen_menor == 5);
}

#endif
