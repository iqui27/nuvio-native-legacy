// Cristais de vidro opticos (Fluxo 07: J-01, J-07, J-10, J-11, A-01..A-13).
// Incluido por src/conquistas.c para compilar nas 7 plataformas sem alterar
// nenhum Makefile/xcodeproj/Android.mk.
//
// Renderizacao procedural SDF 2x2 SSAA + cache LRU de 32 texturas GL (0
// alocacoes por quadro em regime permanente; buffer estatico em BSS).
#ifndef NV_CRISTAL_INC
#define NV_CRISTAL_INC

#include <math.h>
#include <stdint.h>
#include <string.h>

__attribute__((weak)) GLuint gfx_tex_rgba_criar(int w, int h, const unsigned char *rgba) {
  (void)w; (void)h; (void)rgba;
  return 0;
}
__attribute__((weak)) void gfx_tex_rgba_destruir(GLuint tex) { (void)tex; }
__attribute__((weak)) unsigned gfx_ctx_geracao(void) { return 1u; }

enum {
  CR_METAL_NIVEL   = 0,
  CR_METAL_COMUM   = 1,
  CR_METAL_OURO    = 2,
  CR_METAL_PLATINA = 3
};

#define CR_CACHE_MAX  32
#define CR_BUF_MAX_W  484

typedef struct {
  int usado, fam, nivel, texS, metal;
  int pad, texW;
  unsigned lru;
  GLuint tex;
} CrSlot;

static CrSlot crCache[CR_CACHE_MAX];
static GLuint crPecaTex[8];
static unsigned crLruTick;
static unsigned crCtxGen;
static unsigned char crBuf[CR_BUF_MAX_W * CR_BUF_MAX_W * 4];

// Cores base das 6 familias (SPEC-CRISTAIS-E-DELTA-CONTRATO.md 1.1).
static const unsigned CR_FAM_HEX[CQ_FAM_N] = {
  0x5FD0C8u, // 0 Trilhas e listas (Hexagono pointy-top)
  0xF0B86Au, // 1 Diretores (Squircle r=27%)
  0x8AB8F0u, // 2 Explorador (Losango 45 chanfrado)
  0xF0D46Au, // 3 Premios (Escudo pentagonal)
  0xB8A2F0u, // 4 Comunidade (Circulo)
  0xF08A80u  // 5 Temporadas (Octogono regular)
};

static const char *const CR_FAM_ICO[CQ_FAM_N] = {
  "aj_film",
  "aj_clapperboard",
  "aj_compass",
  "aj_ribbon",
  "aj_users",
  "aj_moon"
};

static void crHexRgb(unsigned hex, float *r, float *g, float *b) {
  *r = (float)((hex >> 16) & 255u) / 255.0f;
  *g = (float)((hex >> 8) & 255u) / 255.0f;
  *b = (float)(hex & 255u) / 255.0f;
}

static void cristal_cor_familia(int fam, float *r, float *g, float *b) {
  if (fam < 0 || fam >= CQ_FAM_N) fam = 0;
  crHexRgb(CR_FAM_HEX[fam], r, g, b);
}

static int crResolverTier(int nivel, int metal) {
  if (nivel <= 0) return 0;
  if (metal == CR_METAL_COMUM) return nivel > 3 ? 3 : nivel;
  if (metal == CR_METAL_OURO) return 4;
  if (metal == CR_METAL_PLATINA) return 5;
  return nivel > 5 ? 5 : nivel;
}

static void cristal_cor_ativa(int fam, int nivel, int metal, float *r, float *g, float *b) {
  int tier = crResolverTier(nivel, metal);
  if (tier == 4) { *r = GFX_TOK_R(NV_C_GOLD); *g = GFX_TOK_G(NV_C_GOLD); *b = GFX_TOK_B(NV_C_GOLD); return; }
  if (tier == 5) { *r = GFX_TOK_R(NV_C_AC_GRAFITE); *g = GFX_TOK_G(NV_C_AC_GRAFITE); *b = GFX_TOK_B(NV_C_AC_GRAFITE); return; }
  cristal_cor_familia(fam, r, g, b);
}

static float crClamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

// ------------------------------------------------ Geometrias SDF exatas (100x100)
typedef struct { float x, y; } CrPt;
typedef struct {
  int n;
  float cr;
  CrPt v[8];
} CrPoly;

static int crPolysProntos;
static CrPoly crPolyLosango, crPolyEscudo, crPolyOctogono;

static void crInsetPoly(const CrPt *src, int n, float cr, CrPoly *dst) {
  float nx[8], ny[8], cd[8];
  dst->n = n;
  dst->cr = cr;
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    float ex = src[j].x - src[i].x, ey = src[j].y - src[i].y;
    float len = hypotf(ex, ey);
    if (len < 1e-5f) len = 1.0f;
    // Poligono CW em (+x dir, +y baixo): normal externa = (ey, -ex) / len.
    nx[i] = ey / len;
    ny[i] = -ex / len;
    cd[i] = nx[i] * src[i].x + ny[i] * src[i].y - cr;
  }
  for (int i = 0; i < n; i++) {
    int prev = (i + n - 1) % n;
    float det = nx[prev] * ny[i] - ny[prev] * nx[i];
    if (fabsf(det) < 1e-5f) {
      dst->v[i] = src[i];
    } else {
      dst->v[i].x = (cd[prev] * ny[i] - ny[prev] * cd[i]) / det;
      dst->v[i].y = (nx[prev] * cd[i] - cd[prev] * nx[i]) / det;
    }
  }
}

static void crInitPolys(void) {
  if (crPolysProntos) return;
  crPolysProntos = 1;
  // Explorador: losango 45 chanfrado (extremos +-44.16, diagonais d=35.98, cr=5.84).
  // Interseccao de x=44.16 com (x+y)/sqrt(2)=35.98 -> y = 50.88 - 44.16 = 6.72.
  {
    const CrPt los[8] = {
      { -6.72f, -44.16f }, {  6.72f, -44.16f },
      { 44.16f,  -6.72f }, { 44.16f,   6.72f },
      {  6.72f,  44.16f }, { -6.72f,  44.16f },
      {-44.16f,   6.72f }, {-44.16f,  -6.72f }
    };
    crInsetPoly(los, 8, 5.84f, &crPolyLosango);
  }
  // Premios: escudo pentagonal heraldico (7 vertices exatos do .pen, cr=5.50).
  {
    const CrPt esc[7] = {
      {-27.84f, -42.24f }, { 27.84f, -42.24f },
      { 39.36f, -30.72f }, { 39.36f,   4.80f },
      {  0.00f,  43.20f }, {-39.36f,   4.80f },
      {-39.36f, -30.72f }
    };
    crInsetPoly(esc, 7, 5.50f, &crPolyEscudo);
  }
  // Temporadas: octogono regular apotema 41.24, cr=13.19 (lado reto = 23.24).
  {
    const float a = 41.24f, t = 41.24f * 0.41421356f; // 17.082
    const CrPt oct[8] = {
      { -t, -a }, {  t, -a }, {  a, -t }, {  a,  t },
      {  t,  a }, { -t,  a }, { -a,  t }, { -a, -t }
    };
    crInsetPoly(oct, 8, 13.19f, &crPolyOctogono);
  }
}

static float crSdRoundBox(float x, float y, float bx, float by, float r) {
  float qx = fabsf(x) - (bx - r);
  float qy = fabsf(y) - (by - r);
  float mx = qx > 0.0f ? qx : 0.0f;
  float my = qy > 0.0f ? qy : 0.0f;
  float inside = qx > qy ? qx : qy;
  return hypotf(mx, my) + (inside < 0.0f ? inside : 0.0f) - r;
}

static float crSdHexPointy(float x, float y, float apothem, float cr) {
  float a = apothem - cr;
  float qx = fabsf(y), qy = fabsf(x);
  float k = -0.866025404f * qx + 0.5f * qy;
  if (k < 0.0f) {
    qx -= 2.0f * k * (-0.866025404f);
    qy -= 2.0f * k * 0.5f;
  }
  float lim = 0.577350269f * a;
  qx -= qx < -lim ? -lim : (qx > lim ? lim : qx);
  qy -= a;
  float dist = hypotf(qx, qy) * (qy < 0.0f ? -1.0f : 1.0f);
  return dist - cr;
}

static float crSdConvexPoly(float px, float py, const CrPoly *poly) {
  float d2 = 1e9f;
  int fora = 0;
  for (int i = 0; i < poly->n; i++) {
    int j = (i + 1) % poly->n;
    float ex = poly->v[j].x - poly->v[i].x;
    float ey = poly->v[j].y - poly->v[i].y;
    float wx = px - poly->v[i].x;
    float wy = py - poly->v[i].y;
    float ee = ex * ex + ey * ey;
    float t = ee > 1e-6f ? crClamp01((wx * ex + wy * ey) / ee) : 0.0f;
    float dx = wx - ex * t, dy = wy - ey * t;
    float c2 = dx * dx + dy * dy;
    if (c2 < d2) d2 = c2;
    if (wx * ey - wy * ex > 0.0f) fora = 1;
  }
  float d = sqrtf(d2);
  return (fora ? d : -d) - poly->cr;
}

static float crSdFam(int fam, float x, float y) {
  switch (fam) {
    case CQ_FAM_TRILHA:     return crSdHexPointy(x, y, 39.08f, 10.20f);
    case CQ_FAM_DIRETOR:    return crSdRoundBox(x, y, 48.0f, 48.0f, 25.92f);
    case CQ_FAM_EXPLORADOR: return crSdConvexPoly(x, y, &crPolyLosango);
    case CQ_FAM_PREMIO:     return crSdConvexPoly(x, y, &crPolyEscudo);
    case CQ_FAM_COMUNIDADE: return hypotf(x, y) - 48.0f;
    case CQ_FAM_TEMPORADA:  return crSdConvexPoly(x, y, &crPolyOctogono);
    default:                return hypotf(x, y) - 48.0f;
  }
}

// Composicao over em RGBA pre-multiplicado.
static void crOver(float *dr, float *dg, float *db, float *da,
                   float sr, float sg, float sb, float sa) {
  if (sa <= 0.0001f) return;
  if (sa > 1.0f) sa = 1.0f;
  float inv = 1.0f - sa;
  *dr = sr * sa + (*dr) * inv;
  *dg = sg * sa + (*dg) * inv;
  *db = sb * sa + (*db) * inv;
  *da = sa + (*da) * inv;
}

// Parametro de gradiente linear no quadrado [0,1]^2 para angulo CSS/Pencil (graus).
static float crGradT(float u, float v, float deg) {
  float rad = deg * 0.0174532925f;
  float dx = sinf(rad), dy = -cosf(rad);
  float span = fabsf(dx) + fabsf(dy);
  return crClamp01(0.5f + ((u - 0.5f) * dx + (v - 0.5f) * dy) / span);
}

static float crGaussCov(float dist, float sigma) {
  if (sigma <= 0.01f) return dist <= 0.0f ? 1.0f : 0.0f;
  return 0.5f * erfcf(dist / (sigma * 1.41421356f));
}

// Avalia um subpixel (em coords de viewBox [0..100]) e devolve RGBA pre-multiplicado.
static void crAvaliarSubpixel(int fam, int tier, int S, float pxPerVb,
                              float tr, float tg, float tb,
                              float uVb, float vVb, float edgeFade,
                              float *oR, float *oG, float *oB, float *oA) {
  float x = uVb - 50.0f, y = vVb - 50.0f;
  float dr = 0.0f, dg = 0.0f, db = 0.0f, da = 0.0f;

  // 1. Sombra externa (somente N1..N5): #00000099, dy=0.08*S, blur=0.24*S
  if (tier >= 1) {
    float dSh = crSdFam(fam, x, y - 8.0f);
    float sCov = crGaussCov(dSh, 10.5f) * edgeFade;
    crOver(&dr, &dg, &db, &da, 0.0f, 0.0f, 0.0f, 0.60f * sCov);
  }

  // 2. Bloco de cristal (escala 1.000)
  float d0 = crSdFam(fam, x, y);
  float d0Px = d0 * pxPerVb;
  float m0 = crClamp01(0.5f - d0Px);

  if (m0 > 0.0001f) {
    float u = uVb * 0.01f, v = vVb * 0.01f;
    // 2a. Gradiente linear do vidro escuro translucido
    float lr, lg, lb, la;
    if (tier == 0) {
      float t = crGradT(u, v, 145.0f);
      if (t < 0.60f) {
        float k = t / 0.60f;
        lr = lg = lb = 1.0f;
        la = (13.0f + (4.0f - 13.0f) * k) / 255.0f;
      } else {
        float k = (t - 0.60f) / 0.40f;
        float a0 = 4.0f / 255.0f, a1 = 102.0f / 255.0f;
        float w0 = a0 * (1.0f - k), w1 = a1 * k;
        la = w0 + w1;
        lr = la > 1e-5f ? (1.0f * w0 + (8.0f / 255.0f) * w1) / la : 0.03f;
        lg = la > 1e-5f ? (1.0f * w0 + (9.0f / 255.0f) * w1) / la : 0.035f;
        lb = la > 1e-5f ? (1.0f * w0 + (12.0f / 255.0f) * w1) / la : 0.047f;
      }
    } else {
      float t = crGradT(u, v, 142.0f);
      float topA = (tier == 5 ? 46.0f : 34.0f) / 255.0f; // #FFFFFF2E (N5) / #FFFFFF22 (N1-N4)
      float midA = 9.0f / 255.0f;                        // #FFFFFF09 @ 0.42
      float botA = 166.0f / 255.0f;                      // #0B0C10A6 @ 1.00
      if (t < 0.42f) {
        float k = t / 0.42f;
        lr = lg = lb = 1.0f;
        la = topA + (midA - topA) * k;
      } else {
        float k = (t - 0.42f) / 0.58f;
        float w0 = midA * (1.0f - k), w1 = botA * k;
        la = w0 + w1;
        lr = la > 1e-5f ? (1.0f * w0 + (11.0f / 255.0f) * w1) / la : 0.043f;
        lg = la > 1e-5f ? (1.0f * w0 + (12.0f / 255.0f) * w1) / la : 0.047f;
        lb = la > 1e-5f ? (1.0f * w0 + (16.0f / 255.0f) * w1) / la : 0.063f;
      }
    }
    crOver(&dr, &dg, &db, &da, lr, lg, lb, la * m0);

    // 2b. Bloco radial na cor ativa T (cresce N1->N2->N3; N4 Ouro; N5 Platina)
    if (tier >= 1) {
      float rr = hypotf(x / 57.5f, (y - 22.0f) / 50.0f);
      float a0 = tier == 1 ? (S >= 96 ? 56.0f / 255.0f : 51.0f / 255.0f)
               : tier == 2 ? (69.0f / 255.0f)
               : tier == 3 ? (89.0f / 255.0f)
               : tier == 4 ? (79.0f / 255.0f)
                           : (66.0f / 255.0f);
      float aMid = 20.0f / 255.0f;
      float ra = 0.0f;
      if (rr < 0.52f) {
        float k = rr / 0.52f;
        ra = a0 + (aMid - a0) * k;
      } else if (rr < 0.88f) {
        float k = (rr - 0.52f) / 0.36f;
        ra = aMid * (1.0f - k);
      }
      crOver(&dr, &dg, &db, &da, tr, tg, tb, ra * m0);

      // 2c. Sombras internas (Inner1 specular topo #FFFFFF52; Inner2 bounce base T+4D)
      float dIn1 = crSdFam(fam, x, y - 1.5f / pxPerVb) * pxPerVb;
      float cov1 = crGaussCov(-dIn1, 1.15f);
      crOver(&dr, &dg, &db, &da, 1.0f, 1.0f, 1.0f, (82.0f / 255.0f) * cov1 * m0);

      float dIn2 = crSdFam(fam, x, y + 2.0f / pxPerVb) * pxPerVb;
      float sig2 = fmaxf(1.5f, 0.032f * (float)S);
      float cov2 = crGaussCov(-dIn2, sig2);
      crOver(&dr, &dg, &db, &da, tr, tg, tb, (77.0f / 255.0f) * cov2 * m0);
    }

    // 3. Espessura optica interna (escala 0.8646)
    {
      const float k1 = 0.8646f;
      float d1 = crSdFam(fam, x / k1, y / k1) * k1;
      float d1Px = d1 * pxPerVb;
      float m1 = crClamp01(0.5f - d1Px);
      if (tier >= 1 && m1 > 0.0001f) {
        float u1 = x / (100.0f * k1) + 0.5f;
        float v1 = y / (100.0f * k1) + 0.5f;
        float t1 = crGradT(u1, v1, 135.0f);
        if (t1 < 0.46f) {
          float spA = (24.0f / 255.0f) * (1.0f - t1 / 0.46f);
          crOver(&dr, &dg, &db, &da, 1.0f, 1.0f, 1.0f, spA * m1 * m0);
        }
      }
      // Contorno interno de 1 px alinhado por dentro de d1
      float sw1 = 1.0f;
      float s1 = crClamp01(0.5f - (fabsf(d1Px + 0.5f * sw1) - 0.5f * sw1)) * m0;
      if (s1 > 0.0001f) {
        if (tier == 0)
          crOver(&dr, &dg, &db, &da, 1.0f, 1.0f, 1.0f, (15.0f / 255.0f) * s1);
        else if (tier == 4)
          crOver(&dr, &dg, &db, &da, tr, tg, tb, (69.0f / 255.0f) * s1);
        else if (tier == 5)
          crOver(&dr, &dg, &db, &da, 1.0f, 1.0f, 1.0f, (56.0f / 255.0f) * s1);
        else
          crOver(&dr, &dg, &db, &da, 1.0f, 1.0f, 1.0f, (30.0f / 255.0f) * s1);
      }
    }

    // 4. Faceta prismatica interna (N3-N5: escala 0.7083, ou 0.74 nos minis <=64)
    if (tier >= 3) {
      float k2 = S <= 64 ? 0.74f : 0.7083f;
      float d2 = crSdFam(fam, x / k2, y / k2) * k2;
      float d2Px = d2 * pxPerVb;
      float sw2 = 1.0f;
      float s2 = crClamp01(0.5f - (fabsf(d2Px + 0.5f * sw2) - 0.5f * sw2)) * m0;
      if (s2 > 0.0001f) {
        float fa = tier == 3 ? (59.0f / 255.0f) : (77.0f / 255.0f);
        crOver(&dr, &dg, &db, &da, tr, tg, tb, fa * s2);
      }
    }

    // 5. Caustica inferior (somente N1..N5)
    if (tier >= 1) {
      float cyC = fam == CQ_FAM_EXPLORADOR ? 30.0f
                : fam == CQ_FAM_PREMIO     ? 31.5f
                                           : 37.0f; // 0.80*S losango, 0.815*S escudo, 0.87*S demais
      float hw = fam == CQ_FAM_PREMIO     ? 11.5f
               : fam == CQ_FAM_EXPLORADOR ? 13.0f
                                          : 17.0f;  // w <= 0.34*S sem encostar nas diagonais
      float hh = fmaxf(1.0f / pxPerVb, 0.95f);      // h = max(2px, 0.019*S)
      float dcPx = crSdRoundBox(x, y - cyC, hw, hh, hh) * pxPerVb;
      float sigC = fmaxf(1.3f, 0.014f * (float)S);
      float halo = crGaussCov(dcPx, sigC);
      crOver(&dr, &dg, &db, &da, tr, tg, tb, (153.0f / 255.0f) * halo * m0);
      float core = crClamp01(0.5f - dcPx);
      if (core > 0.0001f) {
        float crR = tr * 0.72f + 0.28f;
        float crG = tg * 0.72f + 0.28f;
        float crB = tb * 0.72f + 0.28f;
        crOver(&dr, &dg, &db, &da, crR, crG, crB, 0.45f * core * m0);
      }
    }

    // 6. Borda externa luminosa (alinhada por dentro de d0)
    {
      float sw0 = tier == 0 ? 1.0f : fmaxf(1.25f, 0.014f * (float)S);
      float s0 = crClamp01(0.5f - (fabsf(d0Px + 0.5f * sw0) - 0.5f * sw0));
      if (s0 > 0.0001f) {
        float br, bg, bb, ba;
        if (tier == 0)      { br = bg = bb = 1.0f; ba = 31.0f / 255.0f; }
        else if (tier == 1) { br = bg = bb = 1.0f; ba = (S >= 96 ? 66.0f : 64.0f) / 255.0f; }
        else if (tier <= 3) { br = bg = bb = 1.0f; ba = 77.0f / 255.0f; }
        else                { br = tr; bg = tg; bb = tb; ba = 184.0f / 255.0f; }
        crOver(&dr, &dg, &db, &da, br, bg, bb, ba * s0);
      }
    }
  }

  *oR = dr; *oG = dg; *oB = db; *oA = da;
}

static int crBucketTamanho(float lado) {
  if (lado <= 57.0f)  return 56;
  if (lado <= 61.0f)  return 58;
  if (lado <= 72.0f)  return 64;
  if (lado <= 84.0f)  return 80;
  if (lado <= 92.0f)  return 88;
  if (lado <= 104.0f) return 96;
  if (lado <= 120.0f) return 112;
  if (lado <= 148.0f) return 128;
  if (lado <= 200.0f) return 168;
  return 324;
}

static void crLimparCacheSeCtxMudou(void) {
  unsigned g = gfx_ctx_geracao();
  if (crCtxGen == g) return;
  crCtxGen = g;
  memset(crCache, 0, sizeof crCache);
  memset(crPecaTex, 0, sizeof crPecaTex);
  crLruTick = 0u;
}

static const CrSlot *crObterSlot(int fam, int nivel, int texS, int metal) {
  crLimparCacheSeCtxMudou();
  crInitPolys();
  if (fam < 0 || fam >= CQ_FAM_N) fam = 0;
  int tier = crResolverTier(nivel, metal);
  int pad = tier == 0 ? 4 : (int)ceilf(0.24f * (float)texS);
  if (pad < 4) pad = 4;
  int texW = texS + 2 * pad;
  if (texW > CR_BUF_MAX_W) {
    pad = (CR_BUF_MAX_W - texS) / 2;
    texW = texS + 2 * pad;
  }

  int livre = -1, lruIdx = 0;
  for (int i = 0; i < CR_CACHE_MAX; i++) {
    if (crCache[i].usado && crCache[i].fam == fam && crCache[i].nivel == tier &&
        crCache[i].texS == texS && crCache[i].metal == metal) {
      crCache[i].lru = ++crLruTick;
      return &crCache[i];
    }
    if (!crCache[i].usado && livre < 0) livre = i;
    if (crCache[i].usado && crCache[i].lru < crCache[lruIdx].lru) lruIdx = i;
  }

  // Na celebracao grande ha luz atras do cristal. A sombra das miniaturas
  // de perfil taparia essa luz, sobretudo no centro do metal.
  float sombra = metal != CR_METAL_NIVEL && texS > 200 ? .30f : 1.0f;
  int dst = livre >= 0 ? livre : lruIdx;
  if (crCache[dst].usado && crCache[dst].tex) {
    gfx_tex_rgba_destruir(crCache[dst].tex);
    crCache[dst].tex = 0;
  }

  float tr, tg, tb;
  cristal_cor_ativa(fam, tier, metal, &tr, &tg, &tb);
  float pxPerVb = (float)texS / 100.0f;
  float invPx = 100.0f / (float)texS;
  static const float ss[4][2] = {
    { 0.25f, 0.25f }, { 0.75f, 0.25f }, { 0.25f, 0.75f }, { 0.75f, 0.75f }
  };

  // Cor de contorno usada para evitar halo escuro em filtragem linear de N0.
  float fallbackR = tier >= 4 ? tr : 1.0f;
  float fallbackG = tier >= 4 ? tg : 1.0f;
  float fallbackB = tier >= 4 ? tb : 1.0f;

  for (int iy = 0; iy < texW; iy++) {
    float fyEdge = fminf((float)(iy + 1), (float)(texW - iy)) / 6.0f;
    if (fyEdge > 1.0f) fyEdge = 1.0f;
    for (int ix = 0; ix < texW; ix++) {
      float fxEdge = fminf((float)(ix + 1), (float)(texW - ix)) / 6.0f;
      if (fxEdge > 1.0f) fxEdge = 1.0f;
      float edgeFade = fxEdge < fyEdge ? fxEdge : fyEdge;

      float sr = 0.0f, sg = 0.0f, sb = 0.0f, sa = 0.0f;
      for (int k = 0; k < 4; k++) {
        float uVb = ((float)ix + ss[k][0] - (float)pad) * invPx;
        float vVb = ((float)iy + ss[k][1] - (float)pad) * invPx;
        float pr, pg, pb, pa;
        crAvaliarSubpixel(fam, tier, texS, pxPerVb, tr, tg, tb, uVb, vVb, edgeFade * sombra,
                          &pr, &pg, &pb, &pa);
        sr += pr; sg += pg; sb += pb; sa += pa;
      }
      sr *= 0.25f; sg *= 0.25f; sb *= 0.25f; sa *= 0.25f;

      unsigned char *out = &crBuf[((size_t)iy * (size_t)texW + (size_t)ix) * 4u];
      if (sa > 0.001f) {
        float invA = 1.0f / sa;
        out[0] = (unsigned char)lroundf(crClamp01(sr * invA) * 255.0f);
        out[1] = (unsigned char)lroundf(crClamp01(sg * invA) * 255.0f);
        out[2] = (unsigned char)lroundf(crClamp01(sb * invA) * 255.0f);
        out[3] = (unsigned char)lroundf(crClamp01(sa) * 255.0f);
      } else {
        out[0] = (unsigned char)(tier == 0 ? lroundf(fallbackR * 255.0f) : 0);
        out[1] = (unsigned char)(tier == 0 ? lroundf(fallbackG * 255.0f) : 0);
        out[2] = (unsigned char)(tier == 0 ? lroundf(fallbackB * 255.0f) : 0);
        out[3] = 0;
      }
    }
  }

  crCache[dst].usado = 1;
  crCache[dst].fam = fam;
  crCache[dst].nivel = tier;
  crCache[dst].texS = texS;
  crCache[dst].metal = metal;
  crCache[dst].pad = pad;
  crCache[dst].texW = texW;
  crCache[dst].lru = ++crLruTick;
  crCache[dst].tex = gfx_tex_rgba_criar(texW, texW, crBuf);
  return &crCache[dst];
}

// ------------------------------------------------ o cristal de vidro (GPU)
// O desenho aprovado (GFX_CRISTAL_F07) custa caro por pixel, entao cada cristal e
// pintado UMA vez num alvo e reaproveitado. Sem alvo (dentro de outra
// miniatura, GPU sem FBO) o chamador cai no cristal antigo, em textura.
#define CV_N 28
#define CV_QUADRO 1.6f        // o alvo leva o halo: 1,6 x o lado da pedra
__attribute__((weak)) int gfx_mini_ativo(void) { return 1; }
__attribute__((weak)) int gfx_snap_ativo(void) { return 0; }
__attribute__((weak)) int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
__attribute__((weak)) void gfx_mini_comecar(GfxMini *m, float x, float y, float e) { (void)m; (void)x; (void)y; (void)e; }
__attribute__((weak)) void gfx_mini_terminar(void) {}
__attribute__((weak)) void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raio, float a) { (void)m; (void)r; (void)raio; (void)a; }
__attribute__((weak)) void gfx_mini_liberar(GfxMini *m) { (void)m; }

typedef struct { int fam, n20, px; unsigned lru; GfxMini m; } CvSlot;
static CvSlot cvSlots[CV_N];
static unsigned cvLru, cvCtx;

static int cvLado(float lado) {
  float q = lado * CV_QUADRO;
  return q <= 72 ? 72 : q <= 112 ? 112 : q <= 176 ? 176 : q <= 288 ? 288 : 464;
}

// Nivel com fracao, em passos de 1/20: e o que deixa o cristal encher.
static int cristal_vidro(float x, float y, float lado, int fam, float nivel, float a) {
  int px = cvLado(lado), n20 = (int)lroundf(fmaxf(0, fminf(5, nivel)) * 20), velho = 0;
  float r, g, b, q = lado * CV_QUADRO;
  CvSlot *s = NULL;
  if (cvCtx != gfx_ctx_geracao()) { memset(cvSlots, 0, sizeof cvSlots); cvCtx = gfx_ctx_geracao(); }
  for (int i = 0; i < CV_N && !s; i++) {
    if (cvSlots[i].m.tex && cvSlots[i].fam == fam && cvSlots[i].n20 == n20 && cvSlots[i].px == px) s = &cvSlots[i];
    if (cvSlots[i].lru < cvSlots[velho].lru) velho = i;
  }
  if (!s) {
    if (gfx_mini_ativo() || gfx_snap_ativo()) return 0;
    // Enchendo: o passo anterior da mesma pedra sai do lugar, sem ocupar outro.
    for (int i = 0; n20 % 20 && i < CV_N; i++)
      if (cvSlots[i].m.tex && cvSlots[i].fam == fam && cvSlots[i].px == px && cvSlots[i].n20 % 20) velho = i;
    s = &cvSlots[velho];
    if (!gfx_mini_alvo(&s->m, px, px)) return 0;
    s->fam = fam; s->n20 = n20; s->px = px;
    cristal_cor_familia(fam, &r, &g, &b);
    gfx_mini_comecar(&s->m, 0, 0, 1);
    gfx_rect((GfxRect){ 0, 0, (float)px, (float)px }, 0, GFX_CRISTAL_F07, n20 / 20.0f, (float)fam, (float)px, 0, r, g, b, 1);
    gfx_mini_terminar();
  }
  s->lru = ++cvLru;
  gfx_mini_desenhar(&s->m, (GfxRect){ x + (lado - q) * .5f, y + (lado - q) * .5f, q, q }, 0, a);
  return 1;
}

static void cristal_simbolo(float x, float y, float lado, const char *icone, float nivel, float a) {
  float s = lado * (lado >= 104 ? .35f : .40f), dy = lado >= 104 ? lado * .065f : 0;
  float t = nivel <= 0 ? 1 : nivel >= 4.5f ? .10f : .97f;      // na platina o fundo e claro
  gfx_icone((GfxRect){ x + (lado - s) * .5f, y + (lado - s) * .5f - dy, s, s }, icone, t, t, nivel >= 4.5f ? .14f : t,
            (nivel <= 0 ? .26f : 1) * a);
}

static void cristal_desenhar(float x, float y, float lado, int fam, int nivel, int metal, float a) {
  if (a < 0.002f || lado < 4.0f) return;
  if (fam < 0 || fam >= CQ_FAM_N) fam = 0;
  int tier = crResolverTier(nivel, metal);
  if (cristal_vidro(x, y, lado, fam, (float)tier, a)) {
    cristal_simbolo(x, y, lado, CR_FAM_ICO[fam], (float)tier, a);
    return;
  }
  int texS = crBucketTamanho(lado);
  const CrSlot *sl = crObterSlot(fam, nivel, texS, metal);
  if (sl && sl->tex) {
    float padEsc = lado * ((float)sl->pad / (float)sl->texS);
    GfxRect qr = { x - padEsc, y - padEsc, lado + 2.0f * padEsc, lado + 2.0f * padEsc };
    gfx_rect(qr, sl->tex, GFX_TEXTO, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, a);
  }

  // Gravura a laser (N0 usa icone da familia apagado #FFFFFF26, NUNCA cadeado!).
  int temFil = (lado >= 104.0f && tier >= 1);
  float ir, ig, ib, ia;
  if (tier == 0)      { ir = 1.0f;   ig = 1.0f;   ib = 1.0f;   ia = 0.15f; }
  else if (tier == 4) { ir = 1.0f;   ig = 0.953f; ib = 0.769f; ia = 1.00f; } // #FFF3C4
  else if (tier == 5) { ir = 1.0f;   ig = 1.0f;   ib = 1.0f;   ia = 1.00f; } // #FFFFFF
  else                { ir = 0.953f; ig = 0.949f; ib = 0.937f; ia = 0.95f; } // #F3F2EFF2

  GfxRect icoR;
  if (temFil) {
    float s = lado * 0.30f;
    icoR = (GfxRect){ x + (lado - s) * 0.5f, y + lado * 0.305f, s, s };
  } else {
    float s = lado * (tier == 0 ? 0.34f : 0.36f);
    icoR = (GfxRect){ x + (lado - s) * 0.5f, y + (lado - s) * 0.5f, s, s };
  }
  gfx_icone(icoR, CR_FAM_ICO[fam], ir, ig, ib, ia * a);

  // 5 filamentos de progresso interno (S >= 112, desbloqueado).
  if (temFil) {
    float fw = roundf(lado * (fam == CQ_FAM_EXPLORADOR && lado >= 250.0f ? 0.047f : 0.062f));
    float fh = fmaxf(2.0f, roundf(lado * 0.0185f));
    float fg = fmaxf(2.0f, roundf(lado * 0.0216f));
    if (fw < 7.0f) fw = 7.0f;
    float totW = 5.0f * fw + 4.0f * fg;
    float fx0 = x + roundf((lado - totW) * 0.5f);
    float fy = y + roundf(lado * (fam == CQ_FAM_EXPLORADOR ? 0.69f : 0.72f));
    int acesos = nivel < 1 ? 1 : (nivel > 5 ? 5 : nivel);
    // O metal da raridade nao altera o progresso (A-09 = 4/5).
    float fr, fgC, fb, fa;
    if (tier == 4)      { fr = 0.961f; fgC = 0.725f; fb = 0.243f; fa = 1.00f; } // #F5B93E
    else if (tier == 5) { fr = 1.000f; fgC = 1.000f; fb = 1.000f; fa = 1.00f; } // #FFFFFF
    else                { fr = 0.953f; fgC = 0.949f; fb = 0.937f; fa = 0.90f; } // #F3F2EFE6
    for (int i = 0; i < 5; i++) {
      GfxRect pill = { fx0 + (float)i * (fw + fg), fy, fw, fh };
      if (i < acesos)
        gfx_cor(pill, 0.5f, fr, fgC, fb, fa * a);
      else
        gfx_cor(pill, 0.5f, 1.0f, 1.0f, 1.0f, (34.0f / 255.0f) * a);
    }
  }
}

// ------------------------------------ 8 facetas triangulares convergentes (A-04)
static GLuint crObterPeca(int k8) {
  crLimparCacheSeCtxMudou();
  k8 &= 7;
  if (crPecaTex[k8]) return crPecaTex[k8];
  const int W = 120;
  float ang = (float)k8 * 0.78539816f;
  float ca = cosf(ang), sa = sinf(ang);
  CrPt tri[3];
  for (int i = 0; i < 3; i++) {
    float a = -1.5707963f + (float)i * 2.0943951f;
    float bx = cosf(a) * 50.0f, by = sinf(a) * 50.0f;
    tri[i].x = bx * ca - by * sa;
    tri[i].y = bx * sa + by * ca;
  }
  CrPoly poly;
  crInsetPoly(tri, 3, 0.0f, &poly);
  float pxPerVb = (float)W / 100.0f;
  float invPx = 100.0f / (float)W;
  static const float ss[4][2] = {
    { 0.25f, 0.25f }, { 0.75f, 0.25f }, { 0.25f, 0.75f }, { 0.75f, 0.75f }
  };
  for (int iy = 0; iy < W; iy++) {
    for (int ix = 0; ix < W; ix++) {
      float rr = 0.0f, gg = 0.0f, bb = 0.0f, aa = 0.0f;
      for (int s = 0; s < 4; s++) {
        float uVb = ((float)ix + ss[s][0]) * invPx;
        float vVb = ((float)iy + ss[s][1]) * invPx;
        float dPx = crSdConvexPoly(uVb - 50.0f, vVb - 50.0f, &poly) * pxPerVb;
        float m = crClamp01(0.5f - dPx);
        float pr = 0.0f, pg = 0.0f, pb = 0.0f, pa = 0.0f;
        if (m > 0.001f) {
          // Linear 145: #FFFFFF48 (0) -> #F3F5F71C (0.5) -> #0B0C108C (1)
          float t = crGradT(uVb * 0.01f, vVb * 0.01f, 145.0f);
          float lr, lg, lb, la;
          if (t < 0.5f) {
            float k = t * 2.0f;
            float a0 = 72.0f / 255.0f, a1 = 28.0f / 255.0f;
            float w0 = a0 * (1.0f - k), w1 = a1 * k;
            la = w0 + w1;
            lr = (w0 + 0.953f * w1) / la;
            lg = (w0 + 0.961f * w1) / la;
            lb = (w0 + 0.969f * w1) / la;
          } else {
            float k = (t - 0.5f) * 2.0f;
            float a0 = 28.0f / 255.0f, a1 = 140.0f / 255.0f;
            float w0 = a0 * (1.0f - k), w1 = a1 * k;
            la = w0 + w1;
            lr = (0.953f * w0 + (11.0f / 255.0f) * w1) / la;
            lg = (0.961f * w0 + (12.0f / 255.0f) * w1) / la;
            lb = (0.969f * w0 + (16.0f / 255.0f) * w1) / la;
          }
          crOver(&pr, &pg, &pb, &pa, lr, lg, lb, la * m);
          // Stroke $ac-grafite (#F3F5F7) 1.5 px
          float st = crClamp01(0.5f - (fabsf(dPx + 0.75f) - 0.75f));
          crOver(&pr, &pg, &pb, &pa, 0.953f, 0.961f, 0.969f, 0.90f * st);
        }
        rr += pr; gg += pg; bb += pb; aa += pa;
      }
      rr *= 0.25f; gg *= 0.25f; bb *= 0.25f; aa *= 0.25f;
      unsigned char *out = &crBuf[((size_t)iy * (size_t)W + (size_t)ix) * 4u];
      if (aa > 0.001f) {
        float invA = 1.0f / aa;
        out[0] = (unsigned char)lroundf(crClamp01(rr * invA) * 255.0f);
        out[1] = (unsigned char)lroundf(crClamp01(gg * invA) * 255.0f);
        out[2] = (unsigned char)lroundf(crClamp01(bb * invA) * 255.0f);
        out[3] = (unsigned char)lroundf(crClamp01(aa) * 255.0f);
      } else {
        out[0] = out[1] = out[2] = 245;
        out[3] = 0;
      }
    }
  }
  crPecaTex[k8] = gfx_tex_rgba_criar(W, W, crBuf);
  return crPecaTex[k8];
}

static void cristal_peca_desenhar(float cx, float cy, float lado, int k8, float a) {
  if (a < 0.002f || lado < 4.0f) return;
  GLuint t = crObterPeca(k8);
  if (!t) return;
  gfx_rect((GfxRect){ cx - lado * 0.5f, cy - lado * 0.5f, lado, lado },
           t, GFX_TEXTO, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, a);
}

#endif
