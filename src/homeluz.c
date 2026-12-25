// LUZ AMBIENTE DA HOME DINAMICA — ver homeluz.h.
#include "homeluz.h"
#include "f01paleta.h"
#include "gfx.h"
#include "tex_cache.h"
#include "ajustes.h"
#include <string.h>

// Neutro do pacote: arte sem cor confiavel (matiz -1) ou sem contraste.
static const F01Paleta NEUTRO = {(NV_C_GLASS_BG >> 8), (NV_C_SOLID_KEY >> 8), (NV_C_HOME21_C_AAB1BC >> 8), (NV_C_GLASS_FG >> 8)};

// CACHE POR IDENTIDADE DA ARTE. So entra paleta CALCULADA: tex_cores que
// devolve 0 (a arte ainda nao decodificou) nao e neutro, e tentar de novo no
// proximo quadro custa uma busca no cache de texturas, nao um decode.
#define LUZ_CACHE 32
static struct { unsigned long h; F01Paleta p; } cache[LUZ_CACHE];
static int nCache, proxCache;

static double linear(unsigned x) {
  double v = (x & 255u) / 255.0;
  return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}
static double lum(uint32_t c) {
  return 0.2126 * linear(c >> 16) + 0.7152 * linear(c >> 8) + 0.0722 * linear(c);
}

static int paletaDe(const char *arte, F01Paleta *out) {
  unsigned char px[16 * 16 * 4];
  unsigned long h;
  if (!arte || !arte[0]) { *out = NEUTRO; return 1; }
  h = tex_hash_public(arte);
  for (int i = 0; i < nCache; i++) if (cache[i].h == h) { *out = cache[i].p; return 1; }
  if (!tex_cores(arte, px)) return 0;
  F01Paleta p = f01_paleta(f01_matiz(px));
  // Contraste da tinta sobre o botao: abaixo de 7:1, o par neutro.
  if ((lum(p.botao) + 0.05) / (lum(p.base) + 0.05) < 7.0) p = NEUTRO;
  cache[proxCache].h = h; cache[proxCache].p = p;
  proxCache = (proxCache + 1) % LUZ_CACHE;
  if (nCache < LUZ_CACHE) nCache++;
  *out = p;
  return 1;
}

static void rgbF(uint32_t c, float o[3]) {
  o[0] = (float)((c >> 16) & 255u) / 255.0f;
  o[1] = (float)((c >> 8) & 255u) / 255.0f;
  o[2] = (float)(c & 255u) / 255.0f;
}
static void paraCor(F01Paleta p, HomeLuzCor *c) {
  rgbF(p.base, c->base); rgbF(p.sombra, c->sombra);
  rgbF(p.luz, c->luz); rgbF(p.botao, c->botao);
}

static HomeLuzCor de, para, atual;
static uint32_t alvoBase = 0xFFFFFFFFu, alvoLuz, alvoBotao, alvoSombra;
static Uint32 t0;
static int iniciado;

void homeluz_alvo(const char *arte, Uint32 agora) { homeluz_alvo_em(arte, agora, -1.0f); }
void homeluz_alvo_em(const char *arte, Uint32 agora, float mistura) {
  F01Paleta p;
  if (!paletaDe(arte, &p)) {
    // Sem a grade ainda: fica com o que esta na tela (nunca pisca no neutro).
    if (!iniciado) { paraCor(NEUTRO, &atual); de = para = atual; iniciado = 1; }
    p.base = alvoBase; p.sombra = alvoSombra; p.luz = alvoLuz; p.botao = alvoBotao;
    if (alvoBase == 0xFFFFFFFFu) return;
  }
  if (!iniciado) {
    paraCor(p, &atual); de = para = atual; iniciado = 1;
    alvoBase = p.base; alvoSombra = p.sombra; alvoLuz = p.luz; alvoBotao = p.botao;
    t0 = agora - 1000u;
  } else if (p.base != alvoBase || p.sombra != alvoSombra || p.luz != alvoLuz || p.botao != alvoBotao) {
    // Interrompida no meio, a troca parte das cores VISIVEIS.
    de = atual; paraCor(p, &para); t0 = agora;
    alvoBase = p.base; alvoSombra = p.sombra; alvoLuz = p.luz; alvoBotao = p.botao;
  }
  const int reduz = ajustes_animacoes_reduzidas();
  // NO MESMO TEMPO DA ARTE (NV_HERO_LUZ_MS em home.c; dono, 25/12/2026: "a mudanca de
  // cor do veu e muito dura"): em 180 ms a cor chegava antes da imagem.
  const float dur = reduz ? 120.0f : 700.0f;
  float t = (float)(agora - t0) / dur;
  if (t > 1.0f) t = 1.0f;
  if (t < 0.0f) t = 0.0f;
  if (!reduz) t = t * t * (3.0f - 2.0f * t);
  if (mistura >= 0.0f) t = mistura;
  float *a = &atual.base[0];
  const float *x = &de.base[0], *y = &para.base[0];
  for (int i = 0; i < 12; i++) a[i] = x[i] + (y[i] - x[i]) * t;
}

const HomeLuzCor *homeluz_cor(void) {
  if (!iniciado) { paraCor(NEUTRO, &atual); de = para = atual; iniciado = 1; }
  return &atual;
}

unsigned homeluz_rgba(const float c[3], unsigned alfa) {
  unsigned r = (unsigned)(c[0] * 255.0f + 0.5f), g = (unsigned)(c[1] * 255.0f + 0.5f),
           b = (unsigned)(c[2] * 255.0f + 0.5f);
  if (alfa > 255u) alfa = 255u;
  return r << 24 | g << 16 | b << 8 | alfa;
}

static unsigned byteA(float a, float k) {
  float v = a * k;
  if (v < 0.0f) v = 0.0f;
  if (v > 255.0f) v = 255.0f;
  return (unsigned)(v + 0.5f);
}
static float lerp(float a, float b, float t) { return a + (b - a) * t; }

// A FORMA dos veus: (u = x / 1920) lateral F5, B8, 24, 00 na base; vertical do destaque e o
// da fileira no mesmo progresso do foco; luz 49 no centro, sombra 66 em 0,58, 00 na borda.
static GfxVeuLuz forma(float p, float cxFileira) {
  return (GfxVeuLuz){
    .px = {0.0f, 0.30f, 0.56f, 0.80f},
    .ax = {GFX_HEXBYTE_F(0xF5), GFX_HEXBYTE_F(0xB8), GFX_HEXBYTE_F(0x24), 0.0f},
    .py = {lerp(0.32f, 0.18f, p), lerp(0.60f, 0.46f, p), lerp(0.86f, 0.66f, p), 1.0f},
    .ay = {0.0f, lerp(0x45, 0x77, p) / 255.0f, lerp(0xDA, 0xEB, p) / 255.0f, 1.0f},
    .cx = lerp(0.08f, cxFileira, p), .cy = lerp(0.93f, 0.71f, p),
    .rx = lerp(0.625f, 0.525f, p), .ry = lerp(0.61f, 0.60f, p),
    .meio = 0.58f, .aCentro = GFX_HEXBYTE_F(0x49), .aMeio = GFX_HEXBYTE_F(0x66) };
}

void homeluz_juntar(float alfa) {
  const HomeLuzCor *c = homeluz_cor();
  const GfxVeuLuz d = forma(0.0f, 0.0f);
  if (alfa > 0.004f) gfx_veu_luz_juntar(&d, c->base, c->luz, c->sombra, alfa);
}

static void fundoDireto(const HomeLuzCor *c, GfxRect tela, float pFileira, float cxFileira, float alfa) {
  const float p = pFileira < 0.0f ? 0.0f : pFileira > 1.0f ? 1.0f : pFileira;
  if (alfa <= 0.004f) return;
  const GfxVeuLuz d = forma(p, cxFileira);
  if (gfx_veu_luz(tela, &d, c->base, c->luz, c->sombra, alfa)) return;
  // Sem o programa pronto, as passadas separadas.
  { unsigned lado[4], pe[4];
    for (int i = 0; i < 4; i++) {
      lado[i] = homeluz_rgba(c->base, byteA(d.ax[i] * 255.0f, alfa));
      pe[i] = homeluz_rgba(c->base, byteA(d.ay[i] * 255.0f, alfa));
    }
    gfx_degrade_par(tela, 0.0f, 4, d.px, lado, 4, d.py, pe); }
  { const float pos[3] = {0.0f, d.meio, 1.0f};
    const unsigned cor[3] = {homeluz_rgba(c->luz, byteA(d.aCentro * 255.0f, alfa)),
                             homeluz_rgba(c->sombra, byteA(d.aMeio * 255.0f, alfa)),
                             homeluz_rgba(c->base, 0)};
    gfx_degrade_radial(tela, d.cx, d.cy, d.rx, d.ry, 3, pos, cor); }
}

// Os veus do destaque parado (pFileira 0) moram assados em gfx.c (GFX_VEU_ASSA),
// com as MESMAS paradas de forma(): mudou uma, mude a outra.
int homeluz_veus(void) {
  const HomeLuzCor *c = homeluz_cor();
  return gfx_veu_assado(c->base, c->sombra, c->luz);
}
void homeluz_fundo(GfxRect tela, float pFileira, float cxFileira, float alfa) {
  if (pFileira <= 0.0f && homeluz_veus()) gfx_veu_assado_desenhar(tela, alfa);
  else fundoDireto(homeluz_cor(), tela, pFileira, cxFileira, alfa);
}
