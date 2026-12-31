// Diagnostic only. Check the frame flags independently just before libmpv
// draws, never converting a clock sample, REDRAW or REPEAT into a valid frame.
#include <mpv/client.h>
#include <mpv/render_gl.h>
static int watching, validCount, forcedFailure, failCount;
void observe_draws(int fail) {
  watching = 1;
  forcedFailure = fail;
  validCount = failCount = 0;
}
int observed_present(void) { return validCount; }
int observed_failure(void) { return failCount; }
static int render_checked(mpv_render_context *r, mpv_render_param *params) {
  if (!watching) return mpv_render_context_render(r, params);
  mpv_render_frame_info info={0};
  int status=mpv_render_context_get_info(r, (mpv_render_param){MPV_RENDER_PARAM_NEXT_FRAME_INFO,&info});
  int rc=mpv_render_context_render(r,params);
  if (rc<0) return rc;
  if (forcedFailure && !failCount && status>=0 && !info.flags) {
    // Report failure AFTER the draw. A direct write has already damaged
    // the old texture at this point, making a weak fallback observable.
    failCount++;
    return MPV_ERROR_GENERIC;
  }
  if (status>=0 && (info.flags & MPV_RENDER_FRAME_INFO_PRESENT) &&
      !(info.flags & (MPV_RENDER_FRAME_INFO_REDRAW | MPV_RENDER_FRAME_INFO_REPEAT))) validCount++;
  return rc;
}
#define mpv_render_context_render render_checked
#include "../src/video_mpv.c"
