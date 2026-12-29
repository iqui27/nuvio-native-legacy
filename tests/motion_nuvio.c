/* cc -std=c99 -Wall -Wextra -Werror -o /tmp/t test_motion_nuvio.c -lm && /tmp/t */
#include <assert.h>
#include <stdio.h>
#include "../src/motion_nuvio.h"
static float corre(NvCurva c, float hz, float seg, float *pico) {
    NvMola m = nv_mola(0.f, c); nv_mola_vai(&m, 1.f, c); if (pico) *pico = 0.f;
    int n = (int)lroundf(seg*hz);
    for (int i = 0; i < n; i++) { nv_mola_anda(&m, 1.f/hz, 0); if (pico && m.x > *pico) *pico = m.x; }
    return m.x;
}
static int assenta(NvCurva c) { /* último ms fora de 1% */
    NvMola m = nv_mola(0.f, c); int u = 0; nv_mola_vai(&m, 1.f, c);
    for (int i = 1; i < 4000; i++) { nv_mola_anda(&m, .001f, 0); if (fabsf(m.x - 1.f) > .01f) u = i; }
    return u;
}
static int metade(NvCurva c) { NvMola m = nv_mola(0.f, c); nv_mola_vai(&m, 1.f, c); int i = 0; while (m.x < .5f) { nv_mola_anda(&m, .001f, 0); i++; } return i; }
int main(void) {
    struct { const char *n; NvCurva c; } t[] = {{"chegar",NV_MV_CHEGAR},{"sair",NV_MV_SAIR},{"foco",NV_MV_FOCO},{"desfoco",NV_MV_DESFOCO},{"toque",NV_MV_TOQUE},{"vizinho",NV_MV_VIZINHO},{"limite",NV_MV_LIMITE},{"ilha_l",NV_MV_ILHA_L},{"ilha_a",NV_MV_ILHA_A},{"texto",NV_MV_TEXTO},{"recuo",NV_MV_RECUO},{"lente",NV_MV_LENTE},{"voo",NV_MV_VOO},{"selo",NV_MV_SELO}};
    for (unsigned i = 0; i < sizeof t/sizeof *t; i++) {
        float p; corre(t[i].c, 1000.f, 4.f, &p);
        printf("%-8s w%-5.1f z%.2f  metade %3d ms  assenta %4d ms  passa %.1f%%\n", t[i].n, t[i].c.w, t[i].c.z, metade(t[i].c), assenta(t[i].c), (p-1.f)*100.f < 0 ? 0 : (p-1.f)*100.f);
        /* mesma posição em 30, 60 e 120 Hz */
        float a = corre(t[i].c,30.f,.2f,0), b = corre(t[i].c,60.f,.2f,0), c = corre(t[i].c,120.f,.2f,0);
        assert(fabsf(a-b) < 1e-3f && fabsf(b-c) < 1e-3f);
        assert(fabsf(corre(t[i].c,60.f,4.f,0) - 1.f) < 1e-3f);
    }
    /* reversão no meio: sem salto de posição nem de velocidade */
    NvMola m = nv_mola(0.f, NV_MV_CHEGAR); nv_mola_vai(&m, 1.f, NV_MV_CHEGAR);
    for (int i = 0; i < 6; i++) nv_mola_anda(&m, 1.f/60.f, 0);
    float x = m.x, v = m.v; nv_mola_vai(&m, 0.f, NV_MV_SAIR); assert(m.x == x && m.v == v);
    nv_mola_anda(&m, 1e-5f, 0); assert(fabsf(m.x - x) < 1e-3f);
    assert(nv_mola_anda(&m, .016f, 1) == 0 && m.x == 0.f);      /* reduzida */
    /* impulso na borda volta ao lugar */
    m = nv_mola(0.f, NV_MV_LIMITE); nv_mola_impulso(&m, NV_MV_LIMITE_V); float pico = 0;
    for (int i = 0; i < 240; i++) { nv_mola_anda(&m, 1.f/60.f, 0); if (m.x > pico) pico = m.x; }
    printf("limite   pico %.1f px\n", pico); assert(pico > 2.f && pico < 8.f && m.x == 0.f);
    assert(nv_cascata_ms(0) == 0 && nv_cascata_ms(3) == 102 && nv_cascata_ms(40) == 238);
    puts("OK"); return 0;
}
