#ifndef NV_PLAYER_PACING_H
#define NV_PLAYER_PACING_H

/* A bare hardware-video frame draws only its transparent hole. Count actual
 * draws so every overlay, including subtitles and global islands, stays live. */
static inline int player_ui_frame(int open, int rects, int others) {
  /* gfx_furo itself counts as one rect and one other (scissored clear). */
  return open && (rects > 1 || others > (rects == 1 ? 1 : 0));
}

/* Skip only a repeated bare frame with the same square video hole; rounded or
 * absent holes have signature zero and must always be presented. */
static inline int player_skip_present(int open, int ui, int lastBare,
                                      unsigned hole, unsigned lastHole) {
  return open && !ui && lastBare && hole && hole == lastHole;
}

/* Native swaps can follow the video plane's clock. With UI visible, use an
 * unpaced swap and bound the full iteration to 60 Hz, including swap time. */
static inline unsigned player_frame_wait(int ui, unsigned elapsed) {
  return ui && elapsed < 16u ? 16u - elapsed : 0u;
}

/* While the source sheet is loading and no video is out yet, keep the UI on
 * the paced path so a busy source wait cannot starve vsync. */
static inline int player_source_ui_unpaced(int ui, int sources, int loading, int video) {
  return ui && !(sources && loading && !video);
}
#endif
