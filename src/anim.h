// Animacao por mola criticamente amortecida, por propriedade.
//
// Por que mola e nao easing de duracao fixa: no D-pad o alvo muda no meio do
// movimento (usuario segura a tecla), e uma tween com duracao precisa ser
// reiniciada a cada troca — o que produz o "engasgo" tipico. A mola so persegue
// o alvo novo a partir da posicao atual, sem descontinuidade.
#ifndef NV_ANIM_H
#define NV_ANIM_H
#include <math.h>
#include <stdint.h>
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
// A taxa nominal: o SDL do Android trunca 23,976 / 29,97 / 59,94 / 119,88 para 23 / 29 / 59 / 119.
static inline int anim_hz_nominal(int hz) {
  int c = hz + 1;
  return c == 24 || c == 30 || c == 48 || c == 60 || c == 120 || c == 144 || c == 240 ? c : hz;
}
static inline float anim_passo_tela(float dt, int hz, float teto, float *resto) {
  // A 24 Hz o quadro tem 41,7 ms: o mesmo tremor passa de 50 e nao e pausa.
  if (hz > 0 && dt > 0.0f && dt <= fmaxf(teto, 1.35f / (float)hz)) {
    float t = 1.0f / (float)hz, total = dt + *resto, n = floorf(total / t + 0.5f);
    if (n >= 1.0f && fabsf(total - n * t) < 0.35f * t) { *resto = total - n * t; return fminf(n * t, teto); }
  }
  *resto = 0.0f;
  return dt > teto ? teto : dt;
}

// Independente de framerate: usa exp(-k*dt), nao um passo fixo por quadro.
static inline float anim_mola(float atual, float alvo, float dt, float rigidez) {
  if (anim_politica_reduzida) return alvo;
  return atual + (alvo - atual) * (1.0f - expf(-rigidez * dt));
}
// `x += (alvo - x) * dt * k` depende da taxa. Esta e a fracao de um quadro que da a
// MESMA curva daquela conta a 60 Hz em qualquer outra taxa (k < 60).
static inline float anim_fracao60(float dt, float k) {
  return dt > 0.0f ? 1.0f - powf(1.0f - k / 60.0f, dt * 60.0f) : 0.0f;
}
// Para quem desenha sem receber `dt`: a fracao `c` que a 60 Hz andava por quadro.
// Sem roteador vai direto ao alvo; o quadro de dt zero (volta do segundo plano) fica onde esta.
static inline float anim_fracao_quadro(float c) {
  return anim_dt_quadro > 0.0f ? anim_fracao60(anim_dt_quadro, c * 60.0f) : anim_quadro_id ? 0.0f : 1.0f;
}
// O INTERVALO DE UMA PECA que guarda o proprio relogio (ilha, folhas, OSD). Em ms
// inteiros a curva treme; aqui vale o passo do quadro, e o relogio da peca so decide
// se ela sumiu. `sumico` ms sem desenhar (0 = nunca) recomeca com `primeiro`.
// A segunda chamada no mesmo quadro devolve 0. Fora do ar por mais de um quadro sem
// recomeco, ou sem roteador (testes), vale o tempo medido.
typedef struct { uint32_t ms; unsigned quadro; } AnimRelogio;
static inline float anim_passo_peca(AnimRelogio *r, uint32_t agora, uint32_t sumico, float primeiro, float teto) {
  uint32_t vao = agora - r->ms;
  unsigned quadros = anim_quadro_id - r->quadro;
  float dt = (float)vao / 1000.0f;
  if (!r->ms || (sumico && vao >= sumico)) dt = primeiro;
  else if (anim_dt_quadro > 0.0f) {
    if (anim_quadro_id ? !quadros : !vao) dt = 0.0f;
    else if (quadros <= 1u) dt = anim_dt_quadro;
  }
  r->ms = agora; r->quadro = anim_quadro_id;
  return dt > teto ? teto : dt;
}
static inline float anim_clamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
// MOLA EXATA (docs/motion): posicao e velocidade resolvidas no instante, sem
// depender do tamanho do quadro. w em rad/s; z = 1 nao passa do ponto.
static inline void anim_mola_exata(float *x, float *v, float alvo, float dt, float w, float z) {
  float d = *x - alvo, v0 = *v;
  if (anim_politica_reduzida) { *x = alvo; *v = 0.0f; return; }
  if (z >= 0.999f) {
    float e = expf(-w * dt), b = v0 + w * d, p = d + b * dt;
    *x = alvo + p * e; *v = (b - w * p) * e;
  } else {
    float a = z * w, q = w * sqrtf(1.0f - z * z), e = expf(-a * dt), c = cosf(q * dt), s = sinf(q * dt), b = (v0 + a * d) / q;
    *x = alvo + e * (d * c + b * s);
    *v = e * (-a * (d * c + b * s) + q * (b * c - d * s));
  }
  if (fabsf(*x - alvo) < 0.0005f && fabsf(*v) < 0.002f) { *x = alvo; *v = 0.0f; }
}
// A MOLA DA ILHA EM QUALQUER TAXA. A curva aprovada foi vista a 60 Hz com quatro
// subpassos por quadro, isto e, passos semi-implicitos de 1/240 s. Dividir o dt
// por quatro muda o passo com a taxa, e com ele a curva. Aqui o MESMO passo de
// 1/240 s e elevado a dt*240 (potencia fechada da matriz 2x2): a 60 Hz sai a
// curva de sempre, e as outras taxas leem pontos dela.
static inline float anim_mola_ilha(float *v, float x, float alvo, float dt, float w, float z) {
  const float h = 1.0f / 240.0f;
  float d = x - alvo, v0 = *v, q = w * h, D = 1.0f - 2.0f * z * q;
  if (anim_politica_reduzida) { *v = 0.0f; return alvo; }
  if (dt <= 0.0f || w <= 0.0f || (d == 0.0f && v0 == 0.0f)) return x;
  if (dt > 0.05f) dt = 0.05f;
  if (D < 0.01f) { anim_mola_exata(&x, v, alvo, dt, w, z); return x; }   // rigida demais para 1/240 s
  float n = dt * 240.0f, m = 1.0f - z * q - 0.5f * q * q;   // m = meio traco
  float a = z * q - 0.5f * q * q, k = z + 0.5f * q;         // a = desvio da diagonal
  float s = q * sqrtf(fabsf(k * k - 1.0f)), c, e;           // autovalores m +- s (ou +- i s)
  if (s < 1e-4f) { c = powf(m, n); e = n * c / m; }
  else if (k < 1.0f) {
    float r = powf(D, 0.5f * n), t = n * atan2f(s, m);
    c = r * cosf(t); e = r * sinf(t) / s;
  } else {
    float p = powf(m + s, n), u = powf(m - s, n);
    c = 0.5f * (p + u); e = 0.5f * (p - u) / s;
  }
  *v = c * v0 + e * (-w * q * d - a * v0);
  return alvo + c * d + e * (a * d + h * D * v0);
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
//
// INVERTER: hoje a mola PARA no instante em que o alvo passa para tras e recomeca
// do zero, como na 2.0.8. `anim_inversao_continua` conserva a velocidade (o gesto
// vira em arco). Muda a sensacao da rolagem: fica DESLIGADA ate o dono decidir;
// NUVIO_INVERSAO=1 liga na bancada (main.c).
__attribute__((weak)) int anim_inversao_continua = 0;
static inline float anim_mola2(float *v, float atual, float alvo, float dt, float w) {
  // Um quadro perdido (aba escondida, decode longo) nao pode virar um passo
  // gigante. A forma fechada evita o overshoot do Euler semi-implicito e
  // continua retargetavel quando o D-pad muda o alvo durante o movimento.
  if (anim_politica_reduzida) { *v = 0.0f; return alvo; }
  if (dt <= 0.0f || w <= 0.0f) return atual;
  if (dt > 0.05f) dt = 0.05f;
  if (!anim_inversao_continua && (alvo - atual) * (*v) < 0.0f) *v = 0.0f;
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

// RETORNO DE BORDA: a seta que bate no fim (ultimo cartao, topo da pagina) nao
// move o foco, e sem resposta nenhuma o controle parece ter falhado. Aqui um
// deslocamento curto na direcao da tecla, que volta a zero com mola.
//
// DUAS FASES, porque a anim_mola2 zera a velocidade que se afasta do alvo e
// um "impulso" puro nao sairia do lugar: a ida persegue `alvo` (= amplitude)
// com a mola de 1a ordem, que parte rapido como uma batida; ao chegar perto
// o alvo vira zero e a volta e a criticamente amortecida, sem overshoot.
//
// Parado (x == 0 e alvo == 0) o passo sai na primeira comparacao. Com a
// politica reduzida nao ha movimento nenhum: bater nao arma e o passo zera.
// `ida` = segundos que faltam da ida. Virar "no quadro em que passou de 90%" fazia
// o pico e a hora da volta dependerem da taxa; aqui vale o instante de 60 Hz.
typedef struct { float x, v, alvo, ida; } AnimBorda;
#define ANIM_BORDA_IDA   32.0f   // rigidez da ida: ~90% em 70 ms
#define ANIM_BORDA_VOLTA NV_MOTION_GLIDE_W   // w da volta, o mesmo NV_MOLA2_SCROLL do deslize
static inline void anim_borda_bater(AnimBorda *b, float amplitude) {
  if (anim_politica_reduzida) return;
  float r = amplitude != 0.0f ? 1.0f - b->x / amplitude : 0.0f;   // quanto falta, de 0 a 1
  float n = r > 0.1f ? ceilf(logf(r * 10.0f) * 60.0f / ANIM_BORDA_IDA - 0.001f) : 1.0f;
  b->alvo = amplitude;
  b->v = 0.0f;
  b->ida = fmaxf(n, 1.0f) / 60.0f;
}
// 1 enquanto ha deslocamento a desenhar.
static inline int anim_borda_passo(AnimBorda *b, float dt, int reduzida) {
  if (b->x == 0.0f && b->alvo == 0.0f) return 0;
  if (reduzida || anim_politica_reduzida) { b->x = b->v = b->alvo = 0.0f; return 0; }
  if (b->alvo != 0.0f) {
    float t = fminf(dt, b->ida);
    b->x = b->x + (b->alvo - b->x) * (1.0f - expf(-ANIM_BORDA_IDA * t));
    b->ida -= t; dt -= t;
    if (b->ida > 1e-5f) return 1;
    b->alvo = 0.0f; b->v = 0.0f;
    if (dt <= 1e-5f) return 1;      // o resto do quadro ja e volta
  }
  b->x = anim_mola2(&b->v, b->x, 0.0f, dt, ANIM_BORDA_VOLTA);
  if (fabsf(b->x) < 0.25f) { b->x = b->v = 0.0f; return 0; }
  return 1;
}

#endif
