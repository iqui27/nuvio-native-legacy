// Horizonte da previa de Perfis: acha o ceu, segue o relevo e recusa o resto.
#include "horizonte.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
enum { W = 1280, H = 720 };
static unsigned char px[W * H * 4], out[HORIZ_N];
static float relevo(int x) { return 0.45f + 0.05f * sinf((float)x * 0.01f); }
static void pintar(int tipo) {
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    unsigned char *q = px + (y * W + x) * 4;
    int ceu = tipo == 0 ? (float)y / H < relevo(x) : tipo == 1;
    int v = tipo == 2 ? ((x / 40 + y / 40) & 1 ? 220 : 20) : ceu ? 180 + y / 40 : 60;
    q[0] = (unsigned char)v; q[1] = (unsigned char)(v * 9 / 10); q[2] = (unsigned char)(v * 8 / 10); q[3] = 255;
  }
}
int main(void) {
  pintar(0);
  assert(horizonte_medir(px, W, H, W * 4, out));
  for (int c = 0; c < HORIZ_N; c++) {
    float esp = (relevo((2 * c + 1) * W / (2 * HORIZ_N)) - HORIZ_Y0) / (HORIZ_Y1 - HORIZ_Y0) * 510.0f;
    assert(fabsf((float)out[c] - esp) <= 5.0f);
  }
  pintar(1); assert(!horizonte_medir(px, W, H, W * 4, out));   // liso ate a base
  pintar(2); assert(!horizonte_medir(px, W, H, W * 4, out));   // sem ceu
  assert(!horizonte_medir(px, 480, 720, W * 4, out));          // cartaz
  assert(!horizonte_medir(NULL, W, H, W * 4, out));
  puts("horizonte: tudo ok");
}
