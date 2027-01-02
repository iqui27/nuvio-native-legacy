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
// e tudo sai de `f`: opacidade da placa, escala, tinta, sombra. O item que perde
// o foco apaga enquanto o novo acende. `dono` separa as listas (um endereco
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

#define FOCO_VIVO_N      1024u    // potencia de 2
#define FOCO_VIVO_SONDAS 12u
#define FOCO_VIVO_VAO    12u      // passos do relogio sem desenho: a lista saiu da tela
typedef struct { uint64_t k; float v; unsigned q; } FocoVivo;
__attribute__((weak)) FocoVivo foco_vivo_tab[FOCO_VIVO_N];
__attribute__((weak)) unsigned foco_vivo_mexeu_q = 0;
// O ultimo foco lido: o botao (bt_ em detail_troca.inc) pega dele a identidade
// da peca para a mola, o brilho e o chute do icone.
__attribute__((weak)) int foco_vivo_ult = -1;
__attribute__((weak)) int foco_vivo_ult_alvo = 0;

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
  foco_vivo_ult = (int)(e - foco_vivo_tab); foco_vivo_ult_alvo = focado != 0;
  if (novo || anim_quadro_id - e->q > FOCO_VIVO_VAO) e->v = abrindo ? alvo : 0.0f;
  else if (e->q == anim_quadro_id) return mola > 0.0f ? e->v : (e->v = alvo);
  e->q = anim_quadro_id;
  if (mola <= 0.0f) return e->v = alvo;
  float dt = anim_dt_quadro > 0.1f ? 0.1f : anim_dt_quadro;
  float v = e->v + (alvo - e->v) * (1.0f - expf(-mola * dt));
  if (fabsf(alvo - v) < 0.004f) v = alvo;
  if (v != e->v) foco_vivo_mexeu_q = anim_quadro_id;
  return e->v = v;
}
static inline float foco_vivo(const void *dono, int item, int focado) {
  return foco_vivo_k(dono, item, focado, (float)NV_MOTION_FOCUS_K);
}

// TAMANHO QUE ACOMPANHA O FOCO (a linha que abre no Guia). A placa acende com
// foco_vivo, que responde no primeiro quadro; o tamanho anda numa mola critica
// (parte parada, sem salto no primeiro quadro). A linha que abre e a que fecha
// usam a mesma frequencia, entao a soma das duas alturas nao muda e as linhas de
// baixo so andam com a rolagem. Nasce assentada; no reduzido, direto.
#define FOCO_MOLA_N 64u
typedef struct { uint64_t k; float x, v; unsigned q; } FocoMola;
__attribute__((weak)) FocoMola foco_mola_tab[FOCO_MOLA_N];

static inline FocoMola *foco_mola_acha(const void *dono, int item, int *novo) {
  uint64_t k = ((uint64_t)(uintptr_t)dono * 0x9E3779B97F4A7C15ull) ^
               ((uint64_t)(uint32_t)item * 0xC2B2AE3D27D4EB4Full);
  k ^= k >> 29;
  if (!k) k = 1;
  FocoMola *velho = 0;
  for (unsigned s = 0; s < FOCO_VIVO_SONDAS; s++) {
    FocoMola *e = &foco_mola_tab[(unsigned)(k + s) & (FOCO_MOLA_N - 1u)];
    if (e->k == k) { *novo = 0; return e; }
    if (!velho || !e->k || (velho->k && anim_quadro_id - e->q > anim_quadro_id - velho->q)) velho = e;
    if (!e->k) break;
  }
  velho->k = k;
  velho->q = 0;
  *novo = 1;
  return velho;
}

static inline float foco_mola(const void *dono, int item, int focado, float w) {
  float alvo = focado ? 1.0f : 0.0f;
  int novo, donoNovo;
  FocoMola *d = foco_mola_acha(dono, (int)0x80000001, &donoNovo);
  int donoVivo = !donoNovo && anim_quadro_id - d->q <= FOCO_VIVO_VAO;
  if (!donoVivo) d->x = 1.0f;
  else if (d->q != anim_quadro_id) d->x = 0.0f;
  int abrindo = d->x > 0.5f;
  d->q = anim_quadro_id;
  FocoMola *e = foco_mola_acha(dono, item, &novo);
  if (novo || anim_quadro_id - e->q > FOCO_VIVO_VAO) { e->x = abrindo ? alvo : 0.0f; e->v = 0.0f; }
  else if (e->q == anim_quadro_id) return e->x;
  e->q = anim_quadro_id;
  if (anim_politica_reduzida || anim_dt_quadro <= 0.0f) { e->v = 0.0f; return e->x = alvo; }
  float antes = e->x;
  e->x = anim_mola2(&e->v, e->x, alvo, anim_dt_quadro, w);
  if (fabsf(alvo - e->x) < 0.002f && fabsf(e->v) < 0.02f) { e->x = alvo; e->v = 0.0f; }
  if (e->x != antes) foco_vivo_mexeu_q = anim_quadro_id;
  return e->x;
}
#define FOCO_MOLA_W 22.0f   // 64% em 100 ms, assenta em ~250 ms a 60 fps
// O valor guardado, sem andar (cena congelada da troca de pagina).
static inline float foco_mola_ver(const void *dono, int item) {
  int novo;
  FocoMola *e = foco_mola_acha(dono, item, &novo);
  if (novo) e->x = 0.0f, e->v = 0.0f;
  return e->x;
}
// 1 enquanto algum foco ainda anda: quem congela a tela em textura espera por isto.
static inline int foco_vivo_mexe(void) {
  return foco_vivo_mexeu_q && anim_quadro_id - foco_vivo_mexeu_q <= 2u;
}
#endif
