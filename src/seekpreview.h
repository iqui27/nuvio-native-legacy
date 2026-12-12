#ifndef NV_SEEKPREVIEW_H
#define NV_SEEKPREVIEW_H
#include <math.h>
#include <stdint.h>

// Half the on-device ten-second grid. Sparse stand-ins remain approximate.
#define SEEKPREVIEW_MAX_S 5.0
typedef struct {
  double cursor, pts;
  uint32_t when;
  unsigned generation;
  int stale, shown, direct;
} SeekPreview;

static inline double seekpreview_confirmar(const SeekPreview *p, double target,
                                          double duration, unsigned generation,
                                          uint32_t now) {
  if (!p->shown || !p->direct || p->stale || p->generation != generation ||
      (uint32_t)(now - p->when) > 250u || !isfinite(target) ||
      !isfinite(p->pts) || !isfinite(p->cursor) || !isfinite(duration) ||
      p->pts < 0 || p->pts > duration || fabs(p->cursor - target) > 0.5 ||
      fabs(p->pts - target) > SEEKPREVIEW_MAX_S) return target;
  return p->pts;
}

static inline double seekpreview_confirmar_tv(const SeekPreview *p, double target, double start,
                                             double duration, unsigned generation, uint32_t now) {
  const double min_step = 9.0, after_keyframe = 0.005;
  double step = target - start;
  if (!isfinite(step) || !isfinite(duration) || target <= 0.0 || target >= duration ||
      fabs(step) < min_step) return target;
  double tile = seekpreview_confirmar(p, target, duration, generation, now);
  // Seek just past the millisecond PTS so float rounding doesn't pick the previous keyframe.
  if (tile == target || tile <= 0.0 || tile + after_keyframe >= duration) return target;
  double landing = tile + after_keyframe;
  return (step > 0.0 ? landing - start >= min_step : start - landing >= min_step) ? landing : target;
}
#endif
