// FOCO VIVO: cada item acende e apaga NO LUGAR (regra em docs/ui-direto/MOVIMENTO.md).
//
// As telas da 2.1 passaram a desenhar o foco como 0/1 (`i == foco`): a placa
// pulava de um item ao outro em um quadro. Em outras, uma placa unica corria
// entre os itens e lia como uma camada arrastada. A 2.0.8 guardava um valor de
// foco POR ITEM, com mola, e nada viajava. Aqui o mesmo valor existe para
// qualquer lista sem que a tela declare estado:
//
//   float f = foco_vivo(&minhaLista, i, i == foco);
//
// e a LUZ sai de `f`: opacidade da placa, tinta, sombra. Ela responde no primeiro
// quadro. O TAMANHO sai do mesmo item por foco_vivo_forma()/foco_vivo_escala(), com a
// mola do estudo do dono (24/12/2026): passa do ponto de leve ao chegar, nunca ao sair,
// e afunda quando o OK e apertado. O item que perde o foco apaga enquanto o novo acende. `dono` separa as listas (um endereco
// estatico); `item` tem de ser estavel (indice do dado, nao a linha na tela).
//
// Chamar no desenho. Varias chamadas no mesmo quadro devolvem o mesmo valor: o
// passo e dado uma vez por quadro. Lista que acabou de aparecer nasce assentada,
// para a tela abrir com o foco aceso, e nao acendendo.
#ifndef NV_FOCOVIVO_H
#define NV_FOCOVIVO_H
#include <math.h>
#include <stdint.h>
#include "anim.h"
#include "pressdip.h"

#define FOCO_VIVO_N      1024u    // potencia de 2
#define FOCO_VIVO_SONDAS 12u
#define FOCO_VIVO_VAO    12u      // passos do relogio sem desenho: a lista saiu da tela
typedef struct { uint64_t k; float v; unsigned q; float forma, vel; unsigned toque; } FocoVivo;
__attribute__((weak)) FocoVivo foco_vivo_tab[FOCO_VIVO_N];
__attribute__((weak)) unsigned foco_vivo_mexeu_q = 0;

// O OK do controle, um so para o app inteiro (main.c da o passo; app.c avisa a tecla).
// `id` muda a cada toque: so afunda quem ja estava em foco na hora, e nunca o item que
// a tela seguinte abrir com o dedo ainda no botao.
typedef struct { PressDip p; float esc, seg; int ap; unsigned id, q; } FocoToque;
__attribute__((weak)) FocoToque foco_toque_g = { { 0, 0, 0, 0 }, 1.0f, 0.0f, 0, 0, 0 };
static inline void foco_toque_tecla(int apertado) {
  if (apertado && !foco_toque_g.ap) { foco_toque_g.id++; foco_toque_g.q = anim_quadro_id; }
  foco_toque_g.ap = apertado;
}
static inline void foco_toque_passo(float dt) {
  if (anim_politica_reduzida) { foco_toque_g.p = (PressDip){ 0, 0, 0, 0 }; foco_toque_g.esc = 1.0f; return; }
  // Um KEYUP que se perdeu (janela sem foco, tecla comida pelo sistema) nao deixa o
  // item afundado para sempre.
  foco_toque_g.seg = foco_toque_g.ap ? foco_toque_g.seg + dt : 0.0f;
  if (foco_toque_g.seg > 1.5f) foco_toque_g.ap = 0;
  foco_toque_g.esc = pressdip_passo(&foco_toque_g.p, foco_toque_g.ap, dt);
}

static inline FocoVivo *foco_vivo_acha(const void *dono, int item, int *novo) {
  uint64_t k = ((uint64_t)(uintptr_t)dono * 0x9E3779B97F4A7C15ull) ^
               ((uint64_t)(uint32_t)item * 0xC2B2AE3D27D4EB4Full);
  k ^= k >> 29;
  if (!k) k = 1;
  FocoVivo *velho = 0;
  for (unsigned s = 0; s < FOCO_VIVO_SONDAS; s++) {
    FocoVivo *e = &foco_vivo_tab[(unsigned)(k + s) & (FOCO_VIVO_N - 1u)];
    if (e->k == k) { *novo = 0; return e; }
    if (!velho || !e->k || (velho->k && anim_quadro_id - e->q > anim_quadro_id - velho->q)) velho = e;
    if (!e->k) break;
  }
  velho->k = k;
  velho->q = 0;
  velho->toque = 0;
  *novo = 1;
  return velho;
}

// `mola`: rigidez; NV_MOTION_FOCUS_K em foco de controle.
static inline float foco_vivo_k(const void *dono, int item, int focado, float mola) {
  float alvo = focado ? 1.0f : 0.0f;
  int novo, donoNovo;
  if (anim_politica_reduzida || anim_dt_quadro <= 0.0f) mola = 0.0f;   // reduzido e testes: direto
  FocoVivo *d = foco_vivo_acha(dono, (int)0x80000001, &donoNovo);
  int donoVivo = !donoNovo && anim_quadro_id - d->q <= FOCO_VIVO_VAO;
  // O dono guarda em v o quadro em que nasceu esta aparicao: no primeiro quadro
  // todos os itens ainda entram assentados.
  if (!donoVivo) d->v = 1.0f;
  else if (d->q != anim_quadro_id) d->v = 0.0f;
  int abrindo = d->v > 0.5f;
  d->q = anim_quadro_id;
  FocoVivo *e = foco_vivo_acha(dono, item, &novo);
  if (novo || anim_quadro_id - e->q > FOCO_VIVO_VAO) {
    e->v = e->forma = abrindo ? alvo : 0.0f;
    e->vel = 0.0f;
    e->toque = 0;
  } else if (e->q == anim_quadro_id) return mola > 0.0f ? e->v : (e->v = e->forma = alvo);
  else if (focado && foco_toque_g.id && anim_quadro_id - foco_toque_g.q <= 2u) e->toque = foco_toque_g.id;
  e->q = anim_quadro_id;
  if (mola <= 0.0f) { e->vel = 0.0f; return e->v = e->forma = alvo; }
  float dt = anim_dt_quadro > 0.1f ? 0.1f : anim_dt_quadro;
  float v = e->v + (alvo - e->v) * (1.0f - expf(-mola * dt));
  if (fabsf(alvo - v) < 0.004f) v = alvo;
  float forma = anim_foco_forma(&e->vel, e->forma, focado, dt);
  if (v != e->v || forma != e->forma || (e->toque == foco_toque_g.id && pressdip_mexe(&foco_toque_g.p)))
    foco_vivo_mexeu_q = anim_quadro_id;
  e->forma = forma;
  return e->v = v;
}
static inline float foco_vivo(const void *dono, int item, int focado) {
  return foco_vivo_k(dono, item, focado, (float)NV_MOTION_FOCUS_K);
}
// O tamanho do mesmo item: 0 parado, 1 em foco, um pouco mais que 1 na chegada.
static inline float foco_vivo_forma(const void *dono, int item, int focado) {
  int novo;
  foco_vivo(dono, item, focado);
  return foco_vivo_acha(dono, item, &novo)->forma;
}
// Quanto o item afunda agora por causa do OK (1 = nada).
static inline float foco_vivo_toque(const void *dono, int item, int focado) {
  int novo;
  if (!focado) return 1.0f;
  foco_vivo(dono, item, focado);
  return foco_vivo_acha(dono, item, &novo)->toque == foco_toque_g.id ? foco_toque_g.esc : 1.0f;
}
// A escala pronta: cresce ate `max` com a mola do foco e afunda com o OK. Com
// Animacoes reduzidas o item nao cresce (o foco fica na cor e na sombra).
static inline float foco_vivo_escala(const void *dono, int item, int focado, float max) {
  if (anim_politica_reduzida) { foco_vivo(dono, item, focado); return 1.0f; }
  return (1.0f + (max - 1.0f) * foco_vivo_forma(dono, item, focado)) * foco_vivo_toque(dono, item, focado);
}
// 1 enquanto algum foco ainda anda: quem congela a tela em textura espera por isto.
static inline int foco_vivo_mexe(void) {
  return foco_vivo_mexeu_q && anim_quadro_id - foco_vivo_mexeu_q <= 2u;
}
#endif
