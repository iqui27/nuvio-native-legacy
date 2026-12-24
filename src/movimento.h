// O PADRAO DE MOVIMENTO DA ILHA, num lugar so.
//
// A ilha do relogio (ilha.c), a Central de Controle que nasce dela e o painel
// Social (salvospainel.c) andam na MESMA mola: subamortecida, com um repique
// curto so na forma ("o pulo da Dynamic Island"), nunca no texto. O dono
// (07/10): "a animacao da ilha tem de manter um padrao; o painel Social esta
// rapido demais e a troca de aba nao tem suavidade".
//
//   MOV_PILULA  w 10,0  zeta 0,72   a forma pequena e os indicadores (~0,45 s)
//   MOV_MODAL   w  7,5  zeta 0,80   a forma grande: modal, painel (~0,7 s)
//   MOV_CORPO   w 10,0  zeta 1,00   texto e conteudo: mesma velocidade, sem repique
//
// AS RECEITAS DO APP (estudo do dono, 24/12/2026). Cada gesto tem um par w,z e nenhuma
// tela inventa o seu; a tabela inteira, com o quando usar, esta em
// docs/ui-direto/MOVIMENTO.md:
//
//   mov_mola(&v, x, alvo, dt, MOV_FOLHA)
//
// Animacoes reduzidas (ajuste ou politica de anim.h): vai direto ao alvo.
#ifndef NV_MOVIMENTO_H
#define NV_MOVIMENTO_H
#include <math.h>
#include "anim.h"
#include "ajustes.h"

#define MOV_PILULA_W ((float)NV_MOTION_ISLAND_PILL_W)
#define MOV_PILULA_Z NV_MOTION_ISLAND_PILL_Z
#define MOV_MODAL_W  NV_MOTION_ISLAND_MODAL_W
#define MOV_MODAL_Z  NV_MOTION_ISLAND_MODAL_Z
#define MOV_CORPO_W  10.0f
#define MOV_CORPO_Z   1.00f

#define MOV_CHEGAR   (float)NV_MOTION_IN_W, 1.0f                         // item que aparece
#define MOV_SAIR     (float)NV_MOTION_OUT_W, 1.0f                        // item que some
#define MOV_FOCO     (float)NV_MOTION_FOCUS_W, NV_MOTION_FOCUS_Z         // tamanho de quem ganha o foco
#define MOV_DESFOCO  (float)NV_MOTION_FOCUS_W, 1.0f                      // tamanho de quem perde
#define MOV_TOQUE    (float)NV_MOTION_PRESS_W, NV_MOTION_PRESS_Z         // volta do afundar no OK
#define MOV_FOLHA    (float)NV_MOTION_SHEET_W, NV_MOTION_SHEET_Z         // folha, painel do player e Dock
#define MOV_TEXTO    (float)NV_MOTION_TEXT_W, 1.0f                       // texto novo no mesmo lugar
#define MOV_TEXTO_SAI (float)NV_MOTION_TEXT_OUT_W, 1.0f                  // o texto que ele troca
#define MOV_RECUO    (float)NV_MOTION_PAGE_W, 1.0f                       // pagina atras da folha
#define MOV_LENTE    NV_MOTION_LENS_W, 1.0f                              // puxar o foco no inicio do filme
#define MOV_VOO      (float)NV_MOTION_FLY_W, NV_MOTION_FLY_Z             // o que sai de um lugar e pousa noutro
#define MOV_SELO     (float)NV_MOTION_SEAL_W, NV_MOTION_SEAL_Z           // confirmacao
#define MOV_ROTULO   (float)NV_MOTION_LABEL_W, NV_MOTION_LABEL_Z         // icone que abre o rotulo

// Mola de 2a ordem (posicao x, velocidade *v): a de anim.h, que tambem ouve o ajuste.
static inline float mov_mola(float *v, float x, float alvo, float dt, float w, float z) {
  if (ajustes_animacoes_reduzidas()) { *v = 0.0f; return alvo; }
  return anim_mola_z(v, x, alvo, dt, w, z);
}
// Como mov_mola, mas assenta de vez (a cauda exponencial nunca chega la, e um
// painel nao pode ficar "animando" para sempre).
static inline float mov_mola_assenta(float *v, float x, float alvo, float dt, float w, float z) {
  x = mov_mola(v, x, alvo, dt, w, z);
  if (fabsf(alvo - x) < 0.0015f && fabsf(*v) < 0.02f) { *v = 0.0f; return alvo; }
  return x;
}
#endif
