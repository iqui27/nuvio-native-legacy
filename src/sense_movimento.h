// O MOVIMENTO DA DOCK, DA ILHA E DO SENSE: o que as tres superficies dividem por cima do
// padrao do app (movfoco.h, movimento.h; regras em docs/ui-direto/MOVIMENTO.md).
#ifndef NV_SENSE_MOVIMENTO_H
#define NV_SENSE_MOVIMENTO_H
#include <stdint.h>
#include "movfoco.h"

// FILEIRA DE BOTOES SOLTOS (movfoco.h) sem estado declarado: `dono` e um endereco
// estatico e `linha` separa as fileiras iguais (um pedido de amizade embaixo do outro).
// O passo e dado uma vez por quadro, no desenho. Como em focovivo.h, a fileira que acabou
// de aparecer nasce assentada, e so afunda quem ja tinha o foco quando o OK desceu.
#define FILA_MOV_N 32
typedef struct { uint64_t k; MovFoco m; unsigned q, chegou, toque; } FilaMov;
static FilaMov filaMov[FILA_MOV_N];
static inline FilaMov *fila_mov(const void *dono, int linha, int foco) {
  uint64_t k = ((uint64_t)(uintptr_t)dono * 0x9E3779B97F4A7C15ull) ^
               ((uint64_t)(uint32_t)linha * 0xC2B2AE3D27D4EB4Full) ^ 1u;
  FilaMov *f = &filaMov[0];
  int i;
  for (i = 0; i < FILA_MOV_N; i++) {
    if (filaMov[i].k == k) { f = &filaMov[i]; break; }
    if (anim_quadro_id - filaMov[i].q > anim_quadro_id - f->q) f = &filaMov[i];
  }
  if (foco >= MOVF_N) foco = -1;
  if (f->k != k || anim_quadro_id - f->q > FOCO_VIVO_VAO || anim_dt_quadro <= 0.0f) {
    memset(f, 0, sizeof *f);
    f->k = k;
    f->m.nasceu = 1; f->m.toqueEsc = 1.0f; f->m.foco = foco;
    if (foco >= 0) f->m.x[foco] = 1.0f;
    f->q = f->chegou = anim_quadro_id;
  }
  if (f->q == anim_quadro_id) return f;
  f->q = anim_quadro_id;
  if (foco != f->m.foco) f->chegou = anim_quadro_id;
  else if (foco >= 0 && foco_toque_g.id && anim_quadro_id - foco_toque_g.q <= 2u &&
           (int)(foco_toque_g.q - f->chegou) >= 0) f->toque = foco_toque_g.id;
  movfoco_passo(&f->m, foco, foco_toque_g.ap && f->toque == foco_toque_g.id,
                anim_dt_quadro > 0.1f ? 0.1f : anim_dt_quadro);
  return f;
}
// A pose do botao `i`; `foco` e o botao em foco nesta fileira, -1 se o foco esta fora.
static inline MovPose fila_pose(const void *dono, int linha, int i, int foco, float max) {
  return movfoco_pose(&fila_mov(dono, linha, foco)->m, i, max);
}
// A seta bateu na ponta da fileira que tem o foco. 0 = nenhuma tem.
static inline int fila_borda(int dir) {
  int i, achou = 0;
  for (i = 0; i < FILA_MOV_N; i++)
    if (filaMov[i].k && filaMov[i].m.foco >= 0 && anim_quadro_id - filaMov[i].q <= 2u) {
      movfoco_borda(&filaMov[i].m, dir);
      achou = 1;
    }
  return achou;
}

// O tamanho de um item de lista ou grade, 0..1 e um pouco mais na chegada. Com
// animacoes reduzidas ele nao cresce: fica a cor.
static inline float foco_tamanho(const void *dono, int item, int focado) {
  float f = foco_vivo_forma(dono, item, focado);
  return anim_politica_reduzida ? 0.0f : f;
}

// CONFIRMAR (MOV_SELO) com relogio proprio: a mola parada, em forma fechada.
static inline float mov_selo(float seg) {
  const float w = (float)NV_MOTION_SEAL_W, z = NV_MOTION_SEAL_Z, r = sqrtf(1.0f - z * z);
  if (anim_politica_reduzida) return 1.0f;
  if (seg <= 0.0f) return 0.0f;
  return 1.0f - expf(-z * w * seg) * (cosf(w * r * seg) + z / r * sinf(w * r * seg));
}

// TROCAR O TEXTO no mesmo lugar: o antigo sai em 80 ms e so entao o novo entra subindo
// NV_MOTION_TEXT_DY. `seg` desde a troca; nunca os dois a meio tom.
#define MOV_TEXTO_SAI_S 0.080f
static inline float mov_texto_sai(float seg) {
  return anim_politica_reduzida ? 0.0f : 1.0f - anim_clamp(seg / MOV_TEXTO_SAI_S, 0.0f, 1.0f);
}
static inline float mov_texto_entra(float seg) {
  return anim_curva_mola(seg - MOV_TEXTO_SAI_S, (float)NV_MOTION_TEXT_W);
}
static inline float mov_texto_dy(float entra) {
  return (float)NV_MOTION_TEXT_DY * (1.0f - entra);
}
#endif
