// O MATERIAL DO BOTAO EM FOCO (dono, 25/12: estudo de seis, escolhido o C).
//
// Toda cor de destaque, fixa ou vinda da arte, passa pela mesma conta em OKLCH:
// fica o matiz, o brilho vai para um de dois degraus (claro com letra escura,
// forte com letra branca) e a saturacao cede um pouco. Assim doze cores parecem
// uma familia, e a letra tem no minimo 4,5:1.
// So a conta, sem desenho: tests/acetinado.c confere o contraste.
//
// RECEITA UNICA (dono, 29/12: "que sempre fique com a mesma qualidade"), para a
// cor que vem da logo ou da arte (`viva`): o brilho nao vem da origem, e a
// saturacao e uma fracao do maximo que o matiz alcanca naquele brilho. So o
// matiz muda de um titulo para outro. Amarelo (70-115 graus) e claro com letra
// escura; o resto e forte com letra branca; sem cor segue a conta de baixo,
// como os acentos fixos e o Tom claro.
#define ACET_FORCA 0.88f
#define ACET_TETO  0.22f
#ifndef NV_ACETINADO_H
#define NV_ACETINADO_H
#include <math.h>
typedef struct { float cima[3], baixo[3], tinta[3]; } Acetinado;

static inline float acet_lin(float c) { return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f); }
static inline float acet_gam(float c) { c = c < 0 ? 0 : c > 1 ? 1 : c; return c <= 0.0031308f ? 12.92f * c : 1.055f * powf(c, 1 / 2.4f) - 0.055f; }
static inline void acet_cor(float L, float C, float h, float *rgb) {
  int k;
  for (k = 0; k < 80; k++, C -= 0.0025f) {      // fora do sRGB: cede a saturacao, nunca o matiz
    float a, b, l, m, s, v[3];
    if (C < 0) C = 0;
    a = C * cosf(h); b = C * sinf(h);
    l = L + 0.3963377774f * a + 0.2158037573f * b; m = L - 0.1055613458f * a - 0.0638541728f * b; s = L - 0.0894841775f * a - 1.2914855480f * b;
    l = l * l * l; m = m * m * m; s = s * s * s;
    v[0] = 4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s;
    v[1] = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s;
    v[2] = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s;
    rgb[0] = acet_gam(v[0]); rgb[1] = acet_gam(v[1]); rgb[2] = acet_gam(v[2]);
    if (C <= 0 || (v[0] > -0.001f && v[0] < 1.001f && v[1] > -0.001f && v[1] < 1.001f && v[2] > -0.001f && v[2] < 1.001f)) return;
  }
}
// O maior croma que cabe no sRGB neste brilho e matiz.
static inline float acet_cmax(float L, float h) {
  float lo = 0, hi = 0.4f;
  int k;
  for (k = 0; k < 20; k++) {
    float C = (lo + hi) * 0.5f, a = C * cosf(h), b = C * sinf(h), l, m, s, x, y, z;
    l = L + 0.3963377774f * a + 0.2158037573f * b; m = L - 0.1055613458f * a - 0.0638541728f * b; s = L - 0.0894841775f * a - 1.2914855480f * b;
    l = l * l * l; m = m * m * m; s = s * s * s;
    x = 4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s;
    y = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s;
    z = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s;
    if (x >= -0.0005f && x <= 1.0005f && y >= -0.0005f && y <= 1.0005f && z >= -0.0005f && z <= 1.0005f) lo = C; else hi = C;
  }
  return lo;
}
// `clara`: a cor pede letra escura (ajustes_acento_tinta <= 0,5).
static inline Acetinado acetinado(float r, float g, float b, int clara, int viva) {
  Acetinado o;
  float lr = acet_lin(r), lg = acet_lin(g), lb = acet_lin(b), l, m, s, L, A, B, C, h, brilho;
  l = cbrtf(0.4122214708f * lr + 0.5363325363f * lg + 0.0514459929f * lb);
  m = cbrtf(0.2119034982f * lr + 0.6806995451f * lg + 0.1073969566f * lb);
  s = cbrtf(0.0883024619f * lr + 0.2817188376f * lg + 0.6299787005f * lb);
  L = 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s;
  A = 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s;
  B = 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s;
  C = sqrtf(A * A + B * B); h = atan2f(B, A);
  if (viva && C >= 0.04f) {
    float graus = h * 57.29578f, cima, baixo;
    if (graus < 0) graus += 360;
    clara = graus >= 70 && graus <= 115;
    cima = clara ? 0.89f : 0.545f; baixo = clara ? 0.845f : 0.49f;
    acet_cor(cima, fminf(acet_cmax(cima, h) * ACET_FORCA, ACET_TETO), h, o.cima);
    acet_cor(baixo, fminf(acet_cmax(baixo, h) * ACET_FORCA, ACET_TETO), h, o.baixo);
    o.tinta[0] = clara ? 21 / 255.0f : 1; o.tinta[1] = clara ? 22 / 255.0f : 1; o.tinta[2] = clara ? 26 / 255.0f : 1;
    return o;
  }
  if (!clara) { brilho = 0.52f; C = fminf(C * 0.86f, 0.15f); }
  else {
    brilho = 0.86f;
    if (C < 0.02f) brilho = L < 0.74f ? 0.74f : L > 0.955f ? 0.955f : L;      // branco segue branco, grafite segue cinza
    C = fminf(C * 0.78f, 0.095f);
  }
  acet_cor(brilho + 0.018f, C, h, o.cima);
  acet_cor(brilho - 0.022f, C, h, o.baixo);
  o.tinta[0] = clara ? 21 / 255.0f : 1; o.tinta[1] = clara ? 22 / 255.0f : 1; o.tinta[2] = clara ? 26 / 255.0f : 1;
  return o;
}
#endif
