/* Model the real interval between collector publication and UI handoff. */
#define NV_TPK
#include "../src/faixas.c"
void test_primary_native_wait(int waiting) {
  legOverlay = waiting ? 0 : -1;
  legOverlayTV = waiting;
}

/* The harness compiles the shared sources without the platform branch in
 * video_tpk.c. These are the no-burn-in/position-certain answers the primary
 * subtitle renderer needs from that branch. */
__attribute__((weak)) int video_tpk_queimada(void) { return -1; }
__attribute__((weak)) int video_pos_incerta(void) { return 0; }
__attribute__((weak)) int video_tpk_cor(int *matriz, int *faixa, int *hdr) {
  if (matriz) *matriz = 0;
  if (faixa) *faixa = 0;
  if (hdr) *hdr = 0;
  return 0;
}
