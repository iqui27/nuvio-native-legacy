// Animacao por mola criticamente amortecida, por propriedade.
//
// Por que mola e nao easing de duracao fixa: no D-pad o alvo muda no meio do
// movimento (usuario segura a tecla), e uma tween com duracao precisa ser
// reiniciada a cada troca — o que produz o "engasgo" tipico. A mola so persegue
// o alvo novo a partir da posicao atual, sem descontinuidade.
#ifndef NV_ANIM_H
#define NV_ANIM_H
#include <math.h>
#include "nv_tokens.h"

// POLITICA DE ANIMACOES REDUZIDAS, num lugar so.
//
// Metade das telas (busca, biblioteca, detalhe, menu, player, guia, avisos...)
// chamava anim_mola sem nunca perguntar pelo ajuste — ligar "Reduzidas" nao
// mudava nada nelas, e o ajuste de acessibilidade valia so para a home. Aqui a
// primitiva mesma obedece: com a bandeira ligada, mola e rampa vao DIRETO ao
// alvo. Quem ja testava o ajuste na chamada continua funcionando igual.
//
// Quem liga e o roteador (app_atualizar), uma vez por quadro, a partir de
// ajustes_animacoes_reduzidas(). E `weak` para o cabecalho continuar sem .c:
// os testes linkam subconjuntos de src/ e nao pode faltar o simbolo em nenhum.
__attribute__((weak)) int anim_politica_reduzida = 0;

// RELOGIO DO QUADRO para quem desenha sem receber `dt` (ex.: a placa do
// segmentado em plrui.c): o roteador grava uma vez por quadro. Sem relogio
// (testes, dt <= 0), quem usa deve ir direto ao alvo, nunca ficar no meio.
__attribute__((weak)) float anim_dt_quadro = 0.0f;
__attribute__((weak)) unsigned anim_quadro_id = 0;

// O passo de animacao de um quadro que a TV mostra a `hz`. O laco mede quando o
// quadro COMECOU, e a fila do compositor faz isso variar (12, 21, 16 ms) com a tela
// mostrando um quadro a cada 16,7: o movimento sai tremido. Perto de um multiplo do
// periodo o passo e o multiplo, e a sobra vai para o proximo (o relogio nao deriva).
// Longe dele (painel em outra taxa) vale a medida. `teto`: depois de um quadro
// perdido a animacao continua de onde estava em vez de saltar.
static inline float anim_passo_tela(float dt, int hz, float teto, float *resto) {
  if (hz > 0 && dt > 0.0f && dt <= teto) {
    float t = 1.0f / (float)hz, total = dt + *resto, n = floorf(total / t + 0.5f);
    if (n >= 1.0f && fabsf(total - n * t) < 0.35f * t) { *resto = total - n * t; return n * t; }
  }
  *resto = 0.0f;
  return dt > teto ? teto : dt;
}

// Independente de framerate: usa exp(-k*dt), nao um passo fixo por quadro.
static inline float anim_mola(float atual, float alvo, float dt, float rigidez) {
  if (anim_politica_reduzida) return alvo;
  return atual + (alvo - atual) * (1.0f - expf(-rigidez * dt));
}
static inline float anim_clamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
static inline float anim_mistura(float a, float b, float t) { return a + (b - a) * t; }

// MOLA DE SEGUNDA ORDEM, CRITICAMENTE AMORTECIDA (posicao + velocidade).
//
// POR QUE ELA EXISTE, ao lado da de cima. MEDIDO na referencia (video do
// aparelho, quadros com carimbo de tempo, tecla DIREITA na fileira "Continuar
// assistindo"): o anel de foco salta para o card novo em UM quadro e e a
// FILEIRA que desliza um passo de card por baixo dele. O deslize chega a
// metade do caminho em ~180 ms, a 83% em ~215 ms, e daí decai como uma
// exponencial de k ~= 12,5 /s ate assentar por volta de 450 ms.
//
// Ou seja: comeca DEVAGAR, acelera, e termina com cauda exponencial. A
// `anim_mola` de primeira ordem faz o contrario — parte com velocidade MAXIMA
// e so desacelera. Ajustada para acertar o meio (k=4,8) ela ainda estaria em
// 89% aos 470 ms, onde a referencia ja esta em 99%; ajustada para acertar a
// cauda (k=12,5) ela cruza a metade aos 55 ms em vez de 180. Nenhum k unico
// serve, porque a forma e outra.
//
// A criticamente amortecida tem exatamente essa forma: p(t) = 1-(1+wt)e^-wt.
// Velocidade inicial zero (partida macia), cauda e^-wt (o k medido) e ZERO
// overshoot — nao "passa do ponto e volta", que e o defeito que a mola crua
// tem em bloco grande. E, como a de primeira ordem, ela PERSEGUE o alvo: se a
// tecla fica presa e o alvo muda no meio do voo, nao ha o que reiniciar.
//
// `v` e a velocidade, guardada pelo chamador junto da posicao. `w` e a
// frequencia em rad/s e vale o k da cauda medida.
static inline float anim_mola2(float *v, float atual, float alvo, float dt, float w) {
  // Um quadro perdido (aba escondida, decode longo) nao pode virar um passo
  // gigante. A forma fechada evita o overshoot do Euler semi-implicito e
  // continua retargetavel quando o D-pad muda o alvo durante o movimento.
  if (anim_politica_reduzida) { *v = 0.0f; return alvo; }
  if (dt <= 0.0f || w <= 0.0f) return atual;
  if (dt > 0.05f) dt = 0.05f;
  if ((alvo - atual) * (*v) < 0.0f) *v = 0.0f;
  float x = atual - alvo;
  float e = expf(-w * dt);
  float c = (*v + w * x) * dt;
  float novo = alvo + (x + c) * e;
  float nv = (*v - w * c) * e;
  if ((alvo > atual && novo > alvo) || (alvo < atual && novo < alvo)) {
    novo = alvo;
    nv = 0.0f;
  }
  *v = nv;
  return novo;
}

// MOLA COM AMORTECIMENTO z (estudo do dono, 24/12/2026; docs/ui-direto/MOVIMENTO.md).
// Solucao exata: mesma posicao em 30, 60 e 120 Hz, e troca de alvo no meio do
// caminho sem salto de posicao nem de velocidade. z < 1 passa do ponto de leve e
// so vale onde ha contato (foco, toque, limite, confirmacao). As receitas (w e z de
// cada gesto) sao os NV_MOTION_* e tem nome em movimento.h.
static inline float anim_mola_z(float *v, float atual, float alvo, float dt, float w, float z) {
  if (anim_politica_reduzida) { *v = 0.0f; return alvo; }
  if (dt <= 0.0f || w <= 0.0f) return atual;
  if (dt > 0.05f) dt = 0.05f;
  float d = atual - alvo;
  if (z >= 0.999f) {
    float e = expf(-w * dt), b = *v + w * d, p = d + b * dt;
    *v = (b - w * p) * e;
    return alvo + p * e;
  }
  float a = z * w, wd = w * sqrtf(1.0f - z * z), e = expf(-a * dt);
  float c = cosf(wd * dt), s = sinf(wd * dt), b = (*v + a * d) / wd;
  *v = e * (wd * (b * c - d * s) - a * (d * c + b * s));
  return alvo + e * (d * c + b * s);
}
// Igual, e assenta de vez: devolve o alvo exato quando nao ha mais o que ver.
static inline float anim_mola_z_assenta(float *v, float atual, float alvo, float dt, float w, float z) {
  float x = anim_mola_z(v, atual, alvo, dt, w, z);
  if (fabsf(x - alvo) < 0.0015f && fabsf(*v) < 0.02f) { *v = 0.0f; return alvo; }
  return x;
}
// O tamanho de um item que ganha ou perde o foco, 0..1 (passa um pouco de 1 ao
// chegar e nunca ao sair). Para quem guarda o proprio vetor; as outras telas usam
// foco_vivo_forma().
static inline float anim_foco_forma(float *v, float atual, int focado, float dt) {
  return anim_mola_z_assenta(v, atual, focado ? 1.0f : 0.0f, dt, (float)NV_MOTION_FOCUS_W,
                             focado ? NV_MOTION_FOCUS_Z : 1.0f);
}
// CHEGAR e SAIR com relogio proprio (`seg` desde o comeco): a mesma curva da mola
// parada, em forma fechada. Sair e duas vezes mais rapido.
static inline float anim_curva_mola(float seg, float w) {
  if (anim_politica_reduzida) return 1.0f;
  if (seg <= 0.0f) return 0.0f;
  float wt = w * seg;
  return wt > 7.0f ? 1.0f : 1.0f - (1.0f + wt) * expf(-wt);
}
static inline float anim_chegar(float seg) { return anim_curva_mola(seg, (float)NV_MOTION_IN_W); }
static inline float anim_sair(float seg)   { return anim_curva_mola(seg, (float)NV_MOTION_OUT_W); }
// Item `i` de uma cascata: 34 ms entre um e outro, oito no maximo.
static inline float anim_chegar_item(float seg, int i) {
  i = i < 0 ? 0 : i > 7 ? 7 : i;
  return anim_chegar(seg - i * (float)NV_MOTION_STAGGER_MS / 1000.0f);
}

// Reduced motion e uma politica, nao um detalhe de cada tela.
static inline float anim_reduzida(float atual, float alvo, int reduzida) {
  return reduzida ? alvo : atual;
}
static inline float anim_mola2_reduzida(float *v, float atual, float alvo,
                                        float dt, float w, int reduzida) {
  if (reduzida) { *v = 0.0f; return alvo; }
  return anim_mola2(v, atual, alvo, dt, w);
}

// Aceleracao e desaceleracao simetricas, para animacao com relogio proprio.
static inline float anim_suave(float t) {
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  return t * t * (3.0f - 2.0f * t);
}

// Parte rapido e assenta devagar, sem passar do alvo (cubica de saida). Para
// deslocamentos com relogio proprio que tem de chegar num tempo certo, como a
// troca deslizada do destaque: sem repique, que num carrossel le como erro.
static inline float anim_saida(float t) {
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  t = 1.0f - t;
  return 1.0f - t * t * t;
}

// Progresso 0..1 com RELOGIO PROPRIO: anda `dt` segundos em direcao a `alvo`
// gastando `ms` no percurso inteiro. Usada onde o tempo precisa bater com uma
// medida (o veu do menu), e nao apenas "assentar rapido".
static inline float anim_rampa(float p, float alvo, float dt, float ms) {
  if (anim_politica_reduzida) return alvo;
  float passo = dt * (1000.0f / ms);
  if (alvo > p) { p += passo; if (p > alvo) p = alvo; }
  else          { p -= passo; if (p < alvo) p = alvo; }
  return p;
}

// Entry clock in seconds, delay/duration in ms. Only the first eight items
// stagger; later items share the eighth delay. Reduced motion skips the clock.
static inline float anim_atraso(float segundos, int item, float atrasoMs, float ms) {
  if (anim_politica_reduzida) return 1.0f;
  int i = item < 0 ? 0 : item > 7 ? 7 : item;
  float dt = fmaxf(0.0f, segundos - i * atrasoMs / 1000.0f);
  return ms > 0 ? anim_rampa(0, 1, dt, ms) : 1.0f;
}

// PILULA QUE ABRE: dois canais ORDENADOS, largura e rotulo. ABRINDO, a
// largura vai primeiro e o rotulo so entra com ela pronta; FECHANDO, o
// rotulo sai primeiro e a largura encolhe depois. O rotulo e desenhado
// INTEIRO — nunca cortado pela largura em crescimento, que fazia o texto
// chegar palavra por palavra, como digitado (detail.c, "Assistir do comeco").
// *rotulo e 0 enquanto *largura nao chegou a 1: e isso que impede o corte.
static inline void anim_expande(float *largura, float *rotulo, float alvo,
                                float dt, float msLargura, float msRotulo) {
  if (anim_politica_reduzida) { *largura = alvo; *rotulo = alvo; return; }
  if (alvo > 0.5f) {
    if (*largura < 1.0f)
      *largura = anim_rampa(*largura, 1.0f, dt, msLargura);
    else
      *rotulo = anim_rampa(*rotulo, 1.0f, dt, msRotulo);
  } else {
    if (*rotulo > 0.0f)
      *rotulo = anim_rampa(*rotulo, 0.0f, dt, msRotulo);
    else
      *largura = anim_rampa(*largura, 0.0f, dt, msLargura);
  }
}

// RESISTIR NO LIMITE: a seta que bate no fim (ultimo cartao, topo da pagina) nao
// move o foco, e sem resposta nenhuma o controle parece ter falhado. Um impulso
// curto na direcao da tecla (NV_MOTION_EDGE_V, uns 4 px) e a mola traz de volta.
// `amplitude` so da o sentido: a medida e uma so no app inteiro.
//
// `anim_borda_erro` e outra coisa: a acao FALHOU (curtida recusada, PIN errado). Ali
// o deslocamento tem de ser visto, e `amplitude` vale em pixels.
//
// Parado o passo sai na primeira comparacao. Com a politica reduzida nada arma.
typedef struct { float x, v, alvo; } AnimBorda;   // alvo != 0: a ida do erro
#define ANIM_BORDA_IDA   32.0f   // rigidez da ida do erro: ~90% em 70 ms
static inline void anim_borda_bater(AnimBorda *b, float amplitude) {
  if (anim_politica_reduzida) return;
  float lado = amplitude > 0.0f ? 1.0f : -1.0f;
  b->alvo = 0.0f;
  if (amplitude == 0.0f || b->x * lado > 2.0f) return;   // tecla presa: um impulso por vez, nao soma
  b->v = lado * (float)NV_MOTION_EDGE_V;
}
static inline void anim_borda_erro(AnimBorda *b, float amplitude) {
  if (anim_politica_reduzida) return;
  b->alvo = amplitude;
  b->v = 0.0f;
}
// 1 enquanto ha deslocamento a desenhar.
static inline int anim_borda_passo(AnimBorda *b, float dt, int reduzida) {
  if (b->x == 0.0f && b->v == 0.0f && b->alvo == 0.0f) return 0;
  if (reduzida || anim_politica_reduzida) { b->x = b->v = b->alvo = 0.0f; return 0; }
  if (b->alvo != 0.0f) {
    b->x = b->x + (b->alvo - b->x) * (1.0f - expf(-ANIM_BORDA_IDA * dt));
    if (fabsf(b->x) >= fabsf(b->alvo) * 0.9f) { b->alvo = 0.0f; b->v = 0.0f; }
    return 1;
  }
  b->x = anim_mola_z(&b->v, b->x, 0.0f, dt, (float)NV_MOTION_EDGE_W, NV_MOTION_EDGE_Z);
  if (fabsf(b->x) < 0.1f && fabsf(b->v) < 4.0f) { b->x = b->v = 0.0f; return 0; }
  return 1;
}

#endif
