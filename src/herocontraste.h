// Home Dinamica. Muda so a pintura da capsula. A mola, o alvo de toque,
// a opacidade da rolagem e o relogio do reflexo continuam do chamador.
#ifndef NV_HEROCONTRASTE_H
#define NV_HEROCONTRASTE_H
#include "acetinado.h"
#include "anim.h"

typedef struct { float luz; unsigned tinta, seta; } HeroPintura;
typedef struct { float x, w, h, brilho; } HeroRotulo;
typedef struct { int escala; float teto; } HeroFaixa;

static inline unsigned hero_atenuar(unsigned cor, float fator) {
  if (fator >= 1.0f) return cor;
  unsigned u = cor & 255u;
  for (int d = 8; d <= 24; d += 8)
    u |= (unsigned)(((cor >> d) & 255u) * fator + 0.5f) << d;
  return u;
}

// Protege tambem a parte do glifo com cobertura de pelo menos 230/255.
// Um nivel em cada sentido cobre a quantizacao da placa e da tinta.
static inline int hero_legivel(const float placa[3], const float tinta[3], int escura) {
  const float peso[3] = { 0.2126f, 0.7152f, 0.0722f };
  float yt = 0, yp = 0;
  for (int i = 0; i < 3; ++i) {
    float p = anim_clamp(placa[i] + (escura ? -1 : 1), 0, 255);
    float t = (230 * tinta[i] + 25 * p) / 255.0f + (escura ? 1 : -1);
    yp += peso[i] * acet_lin(p / 255.0f);
    yt += peso[i] * acet_lin(t / 255.0f);
  }
  return escura ? yp + 0.05f >= 4.55f * (yt + 0.05f) : yt + 0.05f >= 4.55f * (yp + 0.05f);
}

// Para tinta escura, simular o acento sobre preto. Um cinza fixo pode pedir
// uma placa mais opaca do que o amarelo dinamico. So na passagem pelo meio.
static inline float hero_piso(const Acetinado *o) {
  float fundo[3], tinta[3];
  for (int i = 0; i < 3; ++i) {
    fundo[i] = floorf(255 * fminf(o->cima[i], o->baixo[i]));
    tinta[i] = ceilf(255 * o->tinta[i]);
  }
  int lo = 154, hi = 255;
  while (hi - lo > 1) {
    int m = (lo + hi) / 2;
    float p[3];
    for (int i = 0; i < 3; ++i) p[i] = fundo[i] * m / 255.0f;
    if (hero_legivel(p, tinta, 1)) hi = m;
    else lo = m;
  }
  return hi / 255.0f;
}

// Na troca de polaridade, cruzar os dois meios-tons juntos apaga a letra.
// Antes da inversao aproximar o branco do menor brilho de texto (0,94).
// A seta nao recebe o ganho de text.c. O vidro de repouso permanece igual.
static inline HeroPintura hero_pintura(float luz, float bf, float brilho, unsigned mistura,
                                       unsigned repouso, unsigned foco, const Acetinado *o) {
  if (o->tinta[0] > 0.5f) return (HeroPintura){ luz, mistura, mistura };
  if (luz < 0.5f) {
    float w = anim_suave((bf - 0.22f) / 0.14f);
    float k = 1.0f + (0.94f / brilho - 1.0f) * w;
    return (HeroPintura){ fminf(luz, 0.07f), hero_atenuar(repouso, k),
                           hero_atenuar(repouso, 1.0f - 0.06f * w) };
  }
  if (luz < 1) luz = fmaxf(luz, hero_piso(o));
  return (HeroPintura){ luz, foco, foco };
}

// Testa apenas a altura do rotulo, com duas unidades para encaixe e escala.
// No acetinado de tinta branca o reflexo pode retirar o contraste do texto.
static inline int hero_cabe(unsigned cima, unsigned baixo, float y, float branco, int escala, int dose) {
  const float tinta[3] = { branco, branco, branco };
  float placa[3];
  for (int i = 0; i < 3; ++i) {
    int d = 24 - 8 * i;
    float a = (float)((((cima >> d) & 255u) * escala + 127u) / 255u);
    float b = (float)((((baixo >> d) & 255u) * escala + 127u) / 255u);
    float f = fmaxf(a, b) - y * fabsf(a - b);
    placa[i] = f + (255.0f - f) * dose / 255.0f;
  }
  return hero_legivel(placa, tinta, 0);
}

static inline HeroFaixa hero_faixa(unsigned cima, unsigned baixo, float altura, HeroRotulo linha) {
  // Uma entrada na thread de desenho. Ignorar o alfa animado e a posicao.
  static struct {
    unsigned cima, baixo;
    float altura, h, brilho;
    HeroFaixa faixa;
  } cache;
  cima &= ~255u;
  baixo &= ~255u;
  if (cache.cima == cima && cache.baixo == baixo && cache.altura == altura &&
      cache.h == linha.h && cache.brilho == linha.brilho) return cache.faixa;

  float y = fmaxf(0, 0.5f - (linha.h + 4.0f) / (2.0f * altura));
  float branco = floorf(255.0f * fminf(linha.brilho, 1.0f));
  // Primeiro cortar so o brilho que cruza o texto. Se a placa sozinha
  // falhar, reduzir o minimo necessario nas tres componentes por igual.
  int original = hero_cabe(cima, baixo, y, branco, 255, 0);
  int lo = 0, hi = original ? 52 : 255;
  while (hi - lo > 1) {
    int m = (hi + lo) / 2;
    if (hero_cabe(cima, baixo, y, branco, original ? 255 : m, original ? m : 0)) lo = m;
    else hi = m;
  }
  cache.cima = cima; cache.baixo = baixo;
  cache.altura = altura; cache.h = linha.h; cache.brilho = linha.brilho;
  cache.faixa = (HeroFaixa){ original ? 255 : lo, original ? lo / 255.0f : 0.0f };
  return cache.faixa;
}

// Fora do rotulo, deixar o reflexo chegar ao pico original de 20%.
// Tres unidades de folga em cada lado incluem o arredondamento da posicao.
static inline float hero_reflexo(float dose, float centro, float meia, float teto, HeroRotulo linha) {
  float distancia = fmaxf(0.0f, fmaxf(linha.x - centro, centro - (linha.x + linha.w)) - 3.0f);
  if (distancia >= meia || linha.w <= 0) return dose;
  return fminf(dose, teto / (1.0f - distancia / meia));
}
#endif
