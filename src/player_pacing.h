#ifndef NV_PLAYER_PACING_H
#define NV_PLAYER_PACING_H

/* A bare hardware-video frame draws only its transparent hole. Count actual
 * draws so every overlay, including subtitles and global islands, stays live. */
static inline int player_ui_frame(int open, int rects, int others) {
  /* gfx_furo itself counts as one rect and one other (scissored clear). */
  return open && (rects > 1 || others > (rects == 1 ? 1 : 0));
}

/* Android (Homatics Box R 4K Plus, 27/11/2026): with nothing over the video,
 * the UI kept presenting the same transparent 4K hole ~38 times a second. A
 * bare frame identical to the last one presented (same hole) is not swapped:
 * the compositor keeps showing it, and the GPU and memory bandwidth go to the
 * video decoder. The first bare frame after any overlay is still presented.
 * Only a square gfx_furo hole has a signature: a frame with a rounded or no
 * hole (hole == 0) is always presented. */
static inline int player_skip_present(int open, int ui, int lastBare,
                                      unsigned hole, unsigned lastHole) {
  return open && !ui && lastBare && hole && hole == lastHole;
}

/* Native swaps can follow the video plane's clock. With UI visible, use an
 * unpaced swap and bound the full iteration to 60 Hz, including swap time. */
static inline unsigned player_frame_wait(int ui, unsigned elapsed) {
  return ui && elapsed < 16u ? 16u - elapsed : 0u;
}

/* Android throttles the whole app to the frame rate of its video when no other
 * surface asks for a rate (TCL, 23/12/2026: guide over a 30 fps channel ran at
 * exactly 30). The UI asks for the panel rate while it draws over a video or
 * around a preview, and withdraws the request over a bare film, so the panel
 * can still follow the film. */
static inline int player_ui_wants_rate(int video, int open, int ui) {
  return video && (!open || ui);
}

/* While the source sheet is loading and no video is out yet, keep the UI on
 * the paced path so a busy source wait cannot starve vsync. */
static inline int player_source_ui_unpaced(int ui, int sources, int loading, int video) {
  return ui && !(sources && loading && !video);
}
#endif
