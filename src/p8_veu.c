/* Veu continuo do Perfis 8/8. Os brilhos largos sao um raster de 320x180 num
 * quad so; fitas e particulas sao malhas na resolucao da tela (veu_fitas), a
 * cada quadro. Sem o shader das malhas, o raster volta a trazer tudo. O raster
 * custa 15 a 20 ms na TCL (amostrado em 23/12): fica em fio proprio, a 30 Hz, e
 * o fio de desenho so sobe a textura pronta. Sem fio (.wgt, testes), <= 20 Hz. */
#include "p8_veu.h"
#include "gfx.h"
#include "layout.h"
#include "nv_tokens.h"
#include <math.h>
#include <string.h>

#define P8_VEU_W 320
#define P8_VEU_H 180
#define P8_VEU_PART_N 40
#if defined(__EMSCRIPTEN__) || defined(P8_VEU_SINCRONO)
#define P8_VEU_FIO 0
#define P8_VEU_INTERVALO_SEG 0.05 /* 50,000 ms estrito (<= 20 Hz) */
#else
#include <pthread.h>
#define P8_VEU_FIO 1
#define P8_VEU_INTERVALO_SEG 0.033
#endif

static unsigned char veuBuf[P8_VEU_W * P8_VEU_H * 4];
static GLuint veuTex;
static unsigned veuCtxGen;
static int veuTemQuadro;
static int veuUltReduzido = -1;
static int veuUltLeves = -1;
static int veuUltMinimos = -1;
static double veuUltClock;
static double veuAcumSeg;
static float veuPrevTime;
static float veuPrevPhase;
static float veuUltX;
static float veuUltRgb[3];
static float veuUltT, veuUltFase;

static float veu_tok_ch(unsigned tok, int ch) {
    return (float)((tok >> (24 - 8 * ch)) & 255u);
}

static float veu_clamp(float v, float lo, float hi) {
    if (!(v > lo)) return lo;
    if (v > hi) return hi;
    return v;
}

static float veu_smooth(float t) {
    t = veu_clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static float veu_faixa_centro(float x, float settle, float p, float k) {
    return 0.5f - 0.065f * settle
         + 0.105f * sinf(5.4f * x + 0.64f * p + 0.6f * k)
         + 0.041f * sinf(8.0f * x - 0.57f * p + k)
         + 0.058f * k;
}

static float veu_hash01(unsigned n) {
    n ^= n >> 16;
    n *= 2246822519u;
    n ^= n >> 13;
    n *= 3266489917u;
    n ^= n >> 16;
    return (float)(n & 65535u) / 65536.0f;
}

// O gradiente do protótipo interpola a intensidade a 0%, 48% e 100% do raio.
static float veu_luz(float d2) {
    float d = sqrtf(d2);
    return d < 0.48f ? 1.0f - 1.125f * d : (1.0f - d) * (0.46f / 0.52f);
}

static void veu_rasterizar(unsigned char *buf, float t, float p, float focusX, const float ink[3], int comParticulas, int comFitas) {
    static const float ribK[3] = { -1.0f, 1.0f, 0.0f };
    // O leque muda de direção à medida que cruza a tela. Calcular a
    // inclinação por coluna evita trigonometria no laço de pixels.
    float ribInvSpan[3][P8_VEU_W];
    float base[3], pearl[3], sky[3], burst[3], dust[3];
    float b0Col[3], b1Col[3], b2Col[3], crCol[3];
    float ribCor[3][3];
    float settle, opening;
    float b0Amp, b1Amp, b2Amp, crestAmp;
    float crestX, crestY;
    float dx0[P8_VEU_W], dx1[P8_VEU_W], dx2[P8_VEU_W], dx3[P8_VEU_W];
    float mascaraX[P8_VEU_W];
    float ribCentro[3][P8_VEU_W];
    float ribAmp[3][P8_VEU_W];
    float cristaAmp[3][P8_VEU_W];
    int c, ix, iy, r;

    settle = veu_smooth((t - 1.25f) / 1.38f);
    opening = veu_smooth(t / 0.94f);

    b0Amp = 0.28f * opening;
    b1Amp = 0.12f * opening;
    b2Amp = 0.37f * (1.0f - settle) * opening;
    crestX = 0.5f + 0.36f * sinf(p * 0.72f - 1.2f);
    crestY = veu_faixa_centro(crestX, settle, p, 0.0f);
    crestAmp = (0.14f - 0.08f * settle) * opening;

    for (c = 0; c < 3; c++) {
        base[c] = veu_tok_ch(NV_C_P8_VEIL_BASE, c);
        sky[c] = veu_tok_ch(NV_C_P8_VEIL_SKY, c);
        burst[c] = veu_tok_ch(NV_C_P8_VEIL_BURST, c);
        dust[c] = veu_tok_ch(NV_C_P8_DUST, c);
        pearl[c] = veu_clamp(156.0f + 0.38f * ink[c], 0.0f, 255.0f);
        b0Col[c] = ink[c] * b0Amp;
        b1Col[c] = sky[c] * b1Amp;
        b2Col[c] = burst[c] * b2Amp;
        crCol[c] = pearl[c] * crestAmp;
        ribCor[0][c] = ribCor[1][c] = ink[c];
        ribCor[2][c] = pearl[c];
    }

    for (ix = 0; ix < P8_VEU_W; ix++) {
        float x = ((float)ix + 0.5f) * (1.0f / (float)P8_VEU_W);
        float d0 = (x - focusX) * (1.0f / 0.76f);
        float d1 = (x - 0.85f) * (1.0f / 0.48f);
        float d2 = (x - 0.50f) * (1.0f / 0.22f);
        float d3 = (x - crestX) * (1.0f / 0.27f);
        float cx = x - 0.5f;
        float contrast = 1.0f - settle * 0.68f * expf(-(cx * cx) * (1.0f / 0.061f));
        mascaraX[ix] = 2.0f * cx * cx;
        dx0[ix] = d0 * d0;
        dx1[ix] = d1 * d1;
        dx2[ix] = d2 * d2;
        dx3[ix] = d3 * d3;
        for (r = 0; r < 3; r++) {
            float k = ribK[r];
            float light = 0.55f + 0.45f * cosf(8.0f * x - 1.2f * p + k);
            ribCentro[r][ix] = veu_faixa_centro(x, settle, p, k);
            float span = 0.036f + 0.12f * sinf(4.8f * x + p * 0.78f + k * 1.4f)
                         + 0.032f * cosf(7.0f * x - p + 0.55f);
            float op = opening * (0.33f + 0.64f * light) * contrast;
            ribInvSpan[r][ix] = copysignf(1.0f / fmaxf(fabsf(span), 0.001f), span);
            ribAmp[r][ix] = (r == 2 ? 0.33f : 0.42f) * op * veu_smooth(fabsf(span) / 0.006f);
            cristaAmp[r][ix] = (r == 2 ? 0.12f : 0.07f) * op;
        }
    }

    for (iy = 0; iy < P8_VEU_H; iy++) {
        float y = ((float)iy + 0.5f) * (1.0f / (float)P8_VEU_H);
        float mascaraY = (y - 0.42f) * (y - 0.42f) * (0.5f / (0.58f * 0.58f));
        float dy0 = (y - 0.47f) * (1.0f / 0.71f);
        float dy1 = (y - 0.32f) * (1.0f / 0.44f);
        float dy2 = (y - 0.50f) * (1.0f / 0.33f);
        float dy3 = (y - crestY) * (1.0f / 0.085f);
        float dy02 = dy0 * dy0;
        float dy12 = dy1 * dy1;
        float dy22 = dy2 * dy2;
        float dy32 = dy3 * dy3;
        int hasB0 = dy02 < 1.0f;
        int hasB1 = dy12 < 1.0f;
        int hasB2 = (b2Amp > 0.0005f) && (dy22 < 1.0f);
        int hasB3 = (crestAmp > 0.0005f) && (dy32 < 1.0f);
        int ditherRow = iy & 1;
        unsigned char *row = buf + (size_t)iy * (size_t)P8_VEU_W * 4u;

        for (ix = 0; ix < P8_VEU_W; ix++) {
            float rr = base[0];
            float gg = base[1];
            float bb = base[2];
            float d2;
            float dither;
            unsigned char *px = row + (size_t)ix * 4u;

            if (hasB0) {
                d2 = dx0[ix] + dy02;
                if (d2 < 1.0f) {
                    float w = veu_luz(d2);
                    rr += b0Col[0] * w;
                    gg += b0Col[1] * w;
                    bb += b0Col[2] * w;
                }
            }
            if (hasB1) {
                d2 = dx1[ix] + dy12;
                if (d2 < 1.0f) {
                    float w = veu_luz(d2);
                    rr += b1Col[0] * w;
                    gg += b1Col[1] * w;
                    bb += b1Col[2] * w;
                }
            }
            if (hasB2) {
                d2 = dx2[ix] + dy22;
                if (d2 < 1.0f) {
                    float w = veu_luz(d2);
                    rr += b2Col[0] * w;
                    gg += b2Col[1] * w;
                    bb += b2Col[2] * w;
                }
            }

            for (r = 0; comFitas && r < 3; r++) {
                float dy = y - ribCentro[r][ix];
                float q = dy * ribInvSpan[r][ix];
                float d = fabsf(dy) * (float)P8_VEU_H;
                float w = d < 1.0f ? (1.0f - d) * cristaAmp[r][ix] : 0.0f;
                if (q >= 0.0f && q < 1.0f) {
                    float borda = fminf(1.0f, d + 0.5f);
                    w += (1.0f - q) * (1.0f - q) * borda * ribAmp[r][ix];
                } else if (q < 0.0f && d < 0.5f) {
                    w += (0.5f - d) * ribAmp[r][ix];
                }
                rr += ribCor[r][0] * w;
                gg += ribCor[r][1] * w;
                bb += ribCor[r][2] * w;
            }

            if (hasB3) {
                d2 = dx3[ix] + dy32;
                if (d2 < 1.0f) {
                    float w = veu_luz(d2);
                    rr += crCol[0] * w;
                    gg += crCol[1] * w;
                    bb += crCol[2] * w;
                }
            }

            // Ampliada 6x, a grade 2x2 aparecia; o ruido sem padrao nao.
            dither = comFitas ? (float)(((ix & 1) * 2) ^ ditherRow) * 0.25f + 0.125f
                              : veu_hash01((unsigned)(iy * P8_VEU_W + ix) * 2654435761u);
            // #veil no Pencil: elipse centrada em (50%, 42%). A intensidade
            // vai de 60% a 100% e volta a 40% em 5%, 49% e 87% do raio.
            float raio = sqrtf(mascaraX[ix] + mascaraY);
            float mascara = raio < 0.49f
                ? 0.60f + 0.40f * veu_clamp((raio - 0.05f) / 0.44f, 0.0f, 1.0f)
                : 1.00f - 0.60f * veu_clamp((raio - 0.49f) / 0.38f, 0.0f, 1.0f);
            rr = base[0] + (rr - base[0]) * mascara + dither;
            gg = base[1] + (gg - base[1]) * mascara + dither;
            bb = base[2] + (bb - base[2]) * mascara + dither;
            px[0] = (unsigned char)(rr <= 0.0f ? 0 : (rr >= 255.0f ? 255 : (int)rr));
            px[1] = (unsigned char)(gg <= 0.0f ? 0 : (gg >= 255.0f ? 255 : (int)gg));
            px[2] = (unsigned char)(bb <= 0.0f ? 0 : (bb >= 255.0f ? 255 : (int)bb));
            px[3] = 255u;
        }
    }

    if (comParticulas && opening > 0.01f) {
        int i;
        float env = opening * (0.55f + 0.45f * (1.0f - settle * 0.4f));
        for (i = 0; i < P8_VEU_PART_N; i++) {
            unsigned seed = (unsigned)(i + 1) * 2654435761u;
            float bx = veu_hash01(seed + 1u);
            float by = veu_hash01(seed + 2u);
            float vx = (veu_hash01(seed + 3u) - 0.5f) * 0.022f;
            float vy = 0.008f + veu_hash01(seed + 4u) * 0.018f;
            float ph = veu_hash01(seed + 5u) * 6.2831853f;
            float rad = 0.75f + veu_hash01(seed + 6u) * 0.95f;
            float baseA = (0.10f + veu_hash01(seed + 7u) * 0.16f) * env;
            float tw = 0.45f + 0.55f * sinf(p * 1.3f + ph);
            float u = bx + vx * p;
            float v = by - vy * p;
            float cx, cy, a;
            int x0, x1, y0, y1, py, pxI;
            u -= floorf(u);
            v -= floorf(v);
            cx = u * (float)P8_VEU_W;
            cy = v * (float)P8_VEU_H;
            a = baseA * tw;
            x0 = (int)floorf(cx - rad);
            x1 = (int)ceilf(cx + rad);
            y0 = (int)floorf(cy - rad);
            y1 = (int)ceilf(cy + rad);
            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            if (x1 >= P8_VEU_W) x1 = P8_VEU_W - 1;
            if (y1 >= P8_VEU_H) y1 = P8_VEU_H - 1;
            for (py = y0; py <= y1; py++) {
                float dy = ((float)py + 0.5f) - cy;
                for (pxI = x0; pxI <= x1; pxI++) {
                    float dx = ((float)pxI + 0.5f) - cx;
                    float dist2 = (dx * dx + dy * dy) / (rad * rad);
                    if (dist2 < 1.0f) {
                        float w = (1.0f - dist2);
                        unsigned char *dst = buf + ((size_t)py * (size_t)P8_VEU_W + (size_t)pxI) * 4u;
                        w = w * w * a;
                        dst[0] = (unsigned char)veu_clamp((float)dst[0] + dust[0] * w, 0.0f, 255.0f);
                        dst[1] = (unsigned char)veu_clamp((float)dst[1] + dust[1] * w, 0.0f, 255.0f);
                        dst[2] = (unsigned char)veu_clamp((float)dst[2] + dust[2] * w, 0.0f, 255.0f);
                    }
                }
            }
        }
    }
}

#if P8_VEU_FIO
typedef struct { float t, p, x, ink[3]; int particulas, fitas; unsigned ger; } VeuPedido;
static unsigned char veuBufFio[P8_VEU_W * P8_VEU_H * 4];
static pthread_mutex_t veuTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t veuCond = PTHREAD_COND_INITIALIZER;
static VeuPedido veuPed;
static enum { VEU_LIVRE, VEU_PEDIDO, VEU_PRONTO } veuEstado;
static int veuFioVivo;      // 1 = criado, -1 = nao deu: rasteriza no proprio desenho
static unsigned veuGer;     // sobe ao liberar: o raster de uma visita antiga nao sobe
static void *veuFio(void *u) {
    (void)u;
    pthread_mutex_lock(&veuTrava);
    for (;;) {
        VeuPedido d;
        while (veuEstado != VEU_PEDIDO) pthread_cond_wait(&veuCond, &veuTrava);
        d = veuPed;
        pthread_mutex_unlock(&veuTrava);
        veu_rasterizar(veuBufFio, d.t, d.p, d.x, d.ink, d.particulas, d.fitas);
        pthread_mutex_lock(&veuTrava);
        veuEstado = VEU_PRONTO;
    }
    return NULL;
}
static int veuFioPedir(float t, float p, float x, const float ink[3], int particulas, int fitas) {
    if (!veuFioVivo) {
        pthread_t f;
        veuFioVivo = pthread_create(&f, NULL, veuFio, NULL) == 0 ? 1 : -1;
        if (veuFioVivo == 1) pthread_detach(f);
    }
    if (veuFioVivo != 1) return 0;
    pthread_mutex_lock(&veuTrava);
    if (veuEstado == VEU_LIVRE) {
        veuPed = (VeuPedido){ t, p, x, { ink[0], ink[1], ink[2] }, particulas, fitas, veuGer };
        veuEstado = VEU_PEDIDO;
        pthread_cond_signal(&veuCond);
    }
    pthread_mutex_unlock(&veuTrava);
    return 1;
}
static int veuFioOcupado(void) {
    pthread_mutex_lock(&veuTrava);
    int r = veuEstado != VEU_LIVRE;
    pthread_mutex_unlock(&veuTrava);
    return r;
}
#endif

static void veuSubir(const unsigned char *px) {
    glBindTexture(GL_TEXTURE_2D, veuTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, P8_VEU_W, P8_VEU_H, GL_RGBA, GL_UNSIGNED_BYTE, px);
    gfx_tex_esquecer(0);
}

const unsigned char *p8_veu_base(int *w, int *h) {
    float tinta[3];
    for (int c = 0; c < 3; c++) tinta[c] = veu_tok_ch(NV_C_P8_VEIL_PAL_3, c);
    veu_rasterizar(veuBuf, 5.0f, 3.72f, 0.85625f, tinta, 0, 1);
    *w = P8_VEU_W;
    *h = P8_VEU_H;
    return veuBuf;
}

#define P8_FITA_COL 96
#define P8_VEU_PONTOS 64

/* Fitas na GPU: mesma formula do raster, por vertice, na resolucao da tela. */
static void veu_fitas(GfxRect r, float t, float p, const float ink[3], int particulas, float a) {
    static const float ribK[3] = { -1.0f, 1.0f, 0.0f };
    static GfxVeuVert v[2 * (P8_FITA_COL + 1)];
    float settle = veu_smooth((t - 1.25f) / 1.38f), opening = veu_smooth(t / 0.94f);
    float folga = 2.0f / r.h, asp = r.h / r.w, perola[3], pontos[3];
    int i, c, f;
    if (opening <= 0.0f) return;
    for (c = 0; c < 3; c++) {
        perola[c] = veu_clamp(156.0f + 0.38f * ink[c], 0.0f, 255.0f);
        pontos[c] = veu_tok_ch(NV_C_P8_DUST, c);
    }
    for (f = 0; f < 3; f++) {
        float k = ribK[f];
        for (i = 0; i <= P8_FITA_COL; i++) {
            float x = (float)i / (float)P8_FITA_COL, cx = x - 0.5f;
            float m = veu_faixa_centro(x, settle, p, k);
            float dm = (0.567f * cosf(5.4f * x + 0.64f * p + 0.6f * k)
                        + 0.328f * cosf(8.0f * x - 0.57f * p + k)) * asp;
            float vao = 0.036f + 0.12f * sinf(4.8f * x + p * 0.78f + k * 1.4f)
                        + 0.032f * cosf(7.0f * x - p + 0.55f);
            float luz = 0.55f + 0.45f * cosf(8.0f * x - 1.2f * p + k);
            float op = opening * (0.33f + 0.64f * luz)
                       * (1.0f - settle * 0.68f * expf(-(cx * cx) * (1.0f / 0.061f)));
            float corpo = (f == 2 ? 0.33f : 0.42f) * op * veu_smooth(fabsf(vao) / 0.006f);
            float inc = 1.0f / sqrtf(1.0f + dm * dm);
            float borda = folga / inc;
            float y0 = m + fminf(vao, 0.0f) - borda, y1 = m + fmaxf(vao, 0.0f) + borda;
            v[2 * i]     = (GfxVeuVert){ x, y0, y0 - m, vao, op, corpo, inc };
            v[2 * i + 1] = (GfxVeuVert){ x, y1, y1 - m, vao, op, corpo, inc };
        }
        gfx_veu_malha(r, v, 2 * (P8_FITA_COL + 1), 0, f == 2 ? perola : ink, f == 2 ? 0.30f : 0.18f, a);
    }
    if (particulas) {
        static const float canto[6][2] = { {-1,-1}, {1,-1}, {-1,1}, {1,-1}, {1,1}, {-1,1} };
        static GfxVeuVert q[P8_VEU_PONTOS * 6];
        float env = opening * (1.0f - settle * 0.18f);
        for (i = 0; i < P8_VEU_PONTOS; i++) {
            unsigned s = (unsigned)(i + 1) * 2654435761u;
            float x = veu_hash01(s + 1u) + (veu_hash01(s + 3u) - 0.5f) * 0.022f * p;
            float y = veu_hash01(s + 2u) - (0.008f + veu_hash01(s + 4u) * 0.018f) * p;
            float g = veu_hash01(s + 6u), raio = (1.5f + 2.2f * g * g * g) * r.h / 1080.0f;
            float op = (0.14f + veu_hash01(s + 7u) * 0.36f) * env
                       * (0.5f + 0.5f * sinf(p * 1.3f + veu_hash01(s + 5u) * 6.2831853f));
            x -= floorf(x);
            y -= floorf(y);
            for (c = 0; c < 6; c++)
                q[6 * i + c] = (GfxVeuVert){ x + canto[c][0] * raio / r.w, y + canto[c][1] * raio / r.h,
                                             canto[c][0], canto[c][1], op, 0.0f, 1.0f };
        }
        gfx_veu_malha(r, q, P8_VEU_PONTOS * 6, 1, pontos, 0.0f, a);
    }
}

void p8_veu_desenhar(const P8 *cena, int reduzido, float alfa) {
    float a;
    float t;
    float p;
    float focusX;
    float ink[3];
    float maxRgbDiff;
    float aspAnt;
    double clk;
    unsigned gen;
    int tw = 0, th = 0;
    int efLeves, efMinimos, estatico, redFlag, precisaPintar, malhas, comParticulas;
    float repouso, fase;
    int opAnt;
    int c;

    if (!cena || !(alfa > 0.0f) || !isfinite(alfa) || gfx_opacidade_grupo <= 0.0f) return;
    gfx_tamanho_tela(&tw, &th);
    if (tw <= 0 || th <= 0) return;
    gen = gfx_ctx_geracao();
    if (gen == 0u) return;
    if (veuCtxGen != gen) {
        veuTex = 0;
        veuTemQuadro = 0;
        veuUltClock = 0.0;
        veuAcumSeg = 0.0;
        veuPrevTime = 0.0f;
        veuPrevPhase = 0.0f;
        veuCtxGen = gen;
    }

    redFlag = reduzido != 0;
    efLeves = gfx_efeitos_leves() != 0;
    efMinimos = gfx_efeitos_minimos() != 0;
    estatico = redFlag || efMinimos;

    clk = (isfinite(cena->clock) && cena->clock >= 0.0) ? cena->clock : 0.0;
    t = isfinite(cena->time) ? fmaxf(0.0f, cena->time) : 0.0f;
    p = isfinite(cena->phase) ? cena->phase : 0.0f;
    focusX = isfinite(cena->x) ? veu_clamp(cena->x, 0.0f, 1.0f) : 0.5f;
    maxRgbDiff = 0.0f;
    for (c = 0; c < 3; c++) {
        float diff;
        ink[c] = isfinite(cena->rgb[c])
            ? veu_clamp(cena->rgb[c], 0.0f, 255.0f)
            : veu_tok_ch(NV_C_P8_VEIL_INIT, c);
        diff = fabsf(ink[c] - veuUltRgb[c]);
        if (diff > maxRgbDiff) maxRgbDiff = diff;
    }

    malhas = gfx_veu_pronto();
    comParticulas = !redFlag && !efLeves && !efMinimos;
    // No repouso as cristas das quatro pranchas estão em 2,31 / 2,78 /
    // 3,25 / 3,72 rad. A luz segue o perfil sem reiniciar o relógio.
    repouso = 2.31f + 2.67f * (veu_clamp(focusX, 0.328125f, 0.85625f) - 0.328125f);
    fase = p;
    if (!cena->automatic)
        fase += (repouso - (estatico ? 0.0f : 2.0f)) * veu_smooth((t - 1.25f) / 1.38f);

    /* Upload imediato apenas na criacao inicial (tex == 0) ou troca de contexto GL.
     * Apos o primeiro quadro, TODOS os modos (normal, reduzido e efeitos minimos)
     * obedecem estritamente >= 50,000 ms (<= 20 Hz) sem bypass. */
    precisaPintar = 0;
    if (!veuTemQuadro || !veuTex) {
        precisaPintar = 1;
    } else {
        double dtObs = 0.0;
        if (clk > veuUltClock) {
            dtObs = clk - veuUltClock;
        } else if (clk < veuUltClock) {
            dtObs = clk;
        } else if (clk == 0.0 && veuUltClock == 0.0) {
            if (t > veuPrevTime && t < 3599.9f && (t - veuPrevTime) < 1.0f)
                dtObs = (double)t - (double)veuPrevTime;
            else if (p > veuPrevPhase)
                dtObs = ((double)p - (double)veuPrevPhase) / 0.22;
        }
        if (!(dtObs > 0.0)) dtObs = 0.0;
        veuUltClock = clk;
        veuPrevTime = t;
        veuPrevPhase = p;
        veuAcumSeg += dtObs;
        if (veuAcumSeg > 1.0) veuAcumSeg = 1.0;

        if (veuAcumSeg >= P8_VEU_INTERVALO_SEG) {
            int modoMudou = (veuUltReduzido != redFlag) ||
                            (veuUltLeves != efLeves) ||
                            (veuUltMinimos != efMinimos);
            if (modoMudou) {
                precisaPintar = 1;
            } else if (estatico) {
                if (fabsf(focusX - veuUltX) > 0.004f || maxRgbDiff > 1.5f)
                    precisaPintar = 1;
            } else {
                precisaPintar = 1;
            }
        }
    }

#if P8_VEU_FIO
    if (veuTex && veuFioVivo == 1) {
        pthread_mutex_lock(&veuTrava);
        int pronto = veuEstado == VEU_PRONTO, atual = veuPed.ger == veuGer;
        pthread_mutex_unlock(&veuTrava);
        if (pronto) {
            if (atual) veuSubir(veuBufFio);   // o fio espera: o buffer e nosso ate liberar
            pthread_mutex_lock(&veuTrava);
            veuEstado = VEU_LIVRE;
            pthread_mutex_unlock(&veuTrava);
        }
        if (precisaPintar && veuFioOcupado()) precisaPintar = 0;   // o acumulado fica
    }
#endif
    if (precisaPintar) {
#if P8_VEU_FIO
        if (veuTex && veuFioPedir(t, fase, focusX, ink, comParticulas && !malhas, !malhas)) goto pedido;
#endif
        veu_rasterizar(veuBuf, t, fase, focusX, ink, comParticulas && !malhas, !malhas);
        if (!veuTex) {
            veuTex = gfx_tex_rgba_criar(P8_VEU_W, P8_VEU_H, veuBuf);
            if (!veuTex) return;
        } else veuSubir(veuBuf);
#if P8_VEU_FIO
    pedido:
#endif
        veuTemQuadro = 1;
        veuAcumSeg = 0.0;
        veuUltClock = clk;
        veuPrevTime = t;
        veuPrevPhase = p;
        veuUltReduzido = redFlag;
        veuUltLeves = efLeves;
        veuUltMinimos = efMinimos;
        veuUltX = focusX;
        veuUltT = t;
        veuUltFase = fase;
        for (c = 0; c < 3; c++) veuUltRgb[c] = ink[c];
    }

    a = veu_clamp(alfa, 0.0f, 1.0f);
    aspAnt = gfx_tex_aspect_atual;
    opAnt = gfx_arte_opaca_atual;
    gfx_tex_aspect_atual = 0.0f;
    gfx_arte_opaca_atual = 1;
    gfx_rect((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, veuTex, GFX_ARTE,
             0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, a);
    gfx_tex_aspect_atual = aspAnt;
    gfx_arte_opaca_atual = opAnt;
    // Parado (reduzido ou efeitos minimos), a fita fica no instante do raster.
    if (malhas)
        veu_fitas((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, estatico ? veuUltT : t,
                  estatico ? veuUltFase : fase, estatico ? veuUltRgb : ink, comParticulas, a);
}

void p8_veu_liberar(void) {
    if (veuTex) {
        if (veuCtxGen != 0u && veuCtxGen == gfx_ctx_geracao())
            gfx_tex_rgba_destruir(veuTex);
        veuTex = 0;
    }
#if P8_VEU_FIO
    veuGer++;
#endif
    veuCtxGen = 0u;
    veuTemQuadro = 0;
    veuUltClock = 0.0;
    veuAcumSeg = 0.0;
    veuPrevTime = 0.0f;
    veuPrevPhase = 0.0f;
    veuUltReduzido = -1;
    veuUltLeves = -1;
    veuUltMinimos = -1;
}
