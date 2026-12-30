#ifndef NV_IOS_MEDIDAS_H
#define NV_IOS_MEDIDAS_H

#include <math.h>
#include "../src/nv_tokens.h"

#define NV_IOS_ALVO_PT 44.0f
#define NV_IOS_MARGEM_PT 22.0f
#define NV_IOS_LOGO_ALTURA_PT 124.0f
#define NV_IOS_PONTO_PT 8.0f
#define NV_IOS_PASSO_PT 18.0f
#define NV_IOS_PAGINAS 6
#define NV_IOS_BOTAO_PT 232.0f
#define NV_IOS_BOTAO_ALTO_PT 304.0f
#define NV_IOS_LOGO_MAX_PT 245.0f
#define NV_IOS_LARGURA_BASE_PT 466.0f
#define NV_IOS_BOTAO_BASE_PT 395.0f
#define NV_IOS_SECOES_PT 241.0f

typedef struct {
  float largura, altura;
  float esquerda, topo, direita, base;
  float texto;
} IosArea;

static inline void ios_area_dividir(IosArea *area, float xMin, float yMin, float xMax, float yMax) {
  if (xMax <= xMin || yMax <= yMin) return;
  if (yMax - yMin > xMax - xMin) {
    if (xMin > area->esquerda && xMax < area->largura - area->direita)
      area->direita = area->largura - xMin;
  } else if (yMin > area->topo && yMax < area->altura - area->base) {
    area->topo = yMax;
  }
}

static inline float ios_area_util(IosArea area) {
  return fmaxf(1.0f, area.largura - area.esquerda - area.direita);
}

static inline float ios_area_centro(IosArea area) {
  return area.esquerda + ios_area_util(area) * 0.5f;
}

static inline float ios_escala(IosArea area, float largura) {
  return largura / (area.largura > 0 ? area.largura : NV_IOS_LARGURA_BASE_PT);
}

static inline float ios_texto(IosArea area) {
  return fminf(1.3f, fmaxf(0.85f, area.texto));
}

static inline float ios_home_fileira(IosArea area) {
  float limite = area.altura - area.base - NV_IOS_ALVO_PT;
  return fminf(limite, fmaxf(area.topo + NV_IOS_LOGO_ALTURA_PT, area.altura * 0.745f));
}

static inline float ios_detalhe_largura(IosArea area) {
  float alvo = area.altura > 1.8f * area.largura ? NV_IOS_BOTAO_ALTO_PT : NV_IOS_BOTAO_PT;
  return fmaxf(NV_IOS_ALVO_PT, fminf(alvo, ios_area_util(area) - 2 * NV_IOS_MARGEM_PT));
}

static inline float ios_detalhe_botao(IosArea area) {
  if (area.altura <= 0) return NV_IOS_BOTAO_BASE_PT;
  float proporcao = area.altura / fmaxf(area.largura, 1.0f);
  float alvo = proporcao > 1.8f ? area.altura * 0.525f : area.altura - area.base - NV_IOS_ALVO_PT - NV_SP_BLOCKS;
  return fminf(area.altura - area.base - NV_IOS_ALVO_PT,
               fmaxf(area.topo + NV_IOS_LOGO_ALTURA_PT, alvo));
}

static inline float ios_detalhe_secoes(IosArea area) {
  return ios_detalhe_botao(area) + NV_IOS_SECOES_PT + NV_SP_BLOCKS * fmaxf(0, ios_texto(area) - 1);
}

static inline float ios_reposicionar(float valor, float antes, float depois, float limite) {
  float novo = antes > 0 ? valor * depois / antes : valor;
  return fminf(limite, fmaxf(0, novo));
}

extern IosArea ios_area;

#endif
